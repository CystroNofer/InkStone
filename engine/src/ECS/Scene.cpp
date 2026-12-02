#include "pch.h"

#include "Scene.h"
#include "Log.h"

#include "Asset/MaterialManager.h"
#include "Asset/ModelValidation.h"

#include "Gameplay/Component/Camera.h"
#include "Gameplay/Component/Renderable.h"
#include "Gameplay/Component/Transform.h"
#include "Gameplay/Component/PointLight.h"
#include "Rendering/Renderer.h"

#include <algorithm>
#include <filesystem>
#include <limits>
#include <stdexcept>

namespace NXTN {
	SceneHierarchyView::SceneHierarchyView(const Scene& scene) : m_Scene(&scene) {}

	std::vector<Entity> SceneHierarchyView::GetRoots() const
	{
		return m_Scene->GetRoots();
	}

	std::span<const Entity> SceneHierarchyView::GetChildren(Entity entity) const
	{
		return m_Scene->GetChildren(entity);
	}

	std::string_view SceneHierarchyView::GetName(Entity entity) const
	{
		const NameTag* name = m_Scene->TryGetComponent<NameTag>(entity);
		return name ? std::string_view(name->name) : std::string_view("Unnamed Object");
	}

	const void* SceneHierarchyView::GetIdentity() const
	{
		return m_Scene;
	}

	SceneHierarchyView Scene::GetHierarchyView() const&
	{
		return SceneHierarchyView(*this);
	}

	Scene::Scene(std::string name) : m_Name(std::move(name)) {

	}

	Scene::~Scene() {

	}

	std::expected<Entity, ModelError> Scene::InstantiateModel(
		const Model& model, Handle<Material> material, std::optional<Entity> parent)
	{
		std::vector<Entity> created;
		try {
			ModelValidation::ValidateNodes(model.nodes, model.meshes.size());
			ModelValidation::Require(!model.meshes.empty(), "Model has no uploaded meshes");
			for (const std::shared_ptr<Mesh>& mesh : model.meshes) { ModelValidation::Require(mesh != nullptr, "Model contains a null mesh"); }
			ModelValidation::Require(MaterialManager::Get(material) != nullptr, "Invalid material handle");
			ModelValidation::Require(!parent || TryGetComponent<Transform>(*parent), "Instance parent must be live and have Transform");
			size_t count = model.nodes.size();
			for (const ModelNode& node : model.nodes) {
				if (node.meshes.size() > 1) {
					count += node.meshes.size();
				}
			}
			// Reserve before creating entities, so bookkeeping cannot fail after an entity is returned.
			created.reserve(count);
			std::vector<Entity> nodeEntities;
			nodeEntities.reserve(model.nodes.size());
			const std::string filename = std::filesystem::path(model.source).filename().string();
			for (const ModelNode& node : model.nodes) {
				std::string entityName = node.name.empty() ? "Unnamed Node" : node.name;
				if (nodeEntities.empty() && !filename.empty()) { entityName = filename; }
				Entity entity = NewEntity<Transform>(std::move(entityName));
				created.push_back(entity);
				nodeEntities.push_back(entity);
				Transform* transform = TryGetComponent<Transform>(entity);
				ModelValidation::Require(transform != nullptr, "Could not create node Transform");
				transform->position = node.localTransform.position;
				transform->rotation = node.localTransform.rotation;
				transform->scale = node.localTransform.scale;
				ModelValidation::Require(SetParent(entity,
					node.parent ? std::optional<Entity>(nodeEntities[*node.parent]) : parent),
					"Could not parent model node");
				if (node.meshes.size() == 1) {
					ModelValidation::Require(AddComponent<Renderable>(entity, model.meshes[node.meshes.front()], material), "Could not create Renderable");
				}
				else {
					for (size_t i = 0; i < node.meshes.size(); i++) {
						Entity child = NewEntity<Transform>(node.name + " Mesh " + std::to_string(i));
						created.push_back(child);
						ModelValidation::Require(SetParent(child, entity), "Could not parent mesh child");
						ModelValidation::Require(AddComponent<Renderable>(child, model.meshes[node.meshes[i]], material), "Could not create mesh Renderable");
					}
				}
			}
			return created.front();
		}
		catch (const std::exception& error) {
			// Child-first rollback also covers a freshly created node not yet attached to its parent.
			for (std::vector<Entity>::reverse_iterator it = created.rbegin(); it != created.rend(); ++it) {
				DestroyEntity(*it);
			}
			return std::unexpected(ModelError{ model.source, "instantiate", error.what() });
		}
	}

	void Scene::Render(Camera& camera, const Transform& cameraTransform)
	{
		UpdateWorldTransforms();
		Renderer::SetCameraPosition(cameraTransform.position);
		Renderer::SetVPMatrix(mul(camera.GetPMatrix(), GetVMatrix(cameraTransform)));

		// Transform is qureied to filter out nonspatial entities
		// However, it is not used, as the transformation matrix is supplied by the hierarchy
		std::vector<RenderItem> renderItems;
		Each<Renderable, Transform>([&](EntityID id, Renderable& renderable, Transform&)
			{
				if (renderable.meshRef)
				{
					renderItems.emplace_back(m_Hierarchy[id]->worldMatrix, renderable.meshRef, renderable.materialHandle);
				}
			}
		);
		// Light source
		// Point light
		std::vector<PointLightSourceData> pointLights;
		Each<PointLight, Transform>([&](EntityID id, PointLight& pointLight, Transform&)
			{
				pointLights.emplace_back(
					PointLightSourceData{
						vec3 {
							m_Hierarchy[id]->worldMatrix[0][3],
							m_Hierarchy[id]->worldMatrix[1][3],
							m_Hierarchy[id]->worldMatrix[2][3],
						},
						pointLight.intensity,
						pointLight.color,
						pointLight.range
					}
				);
			}
		);

		Renderer::DrawMesh(renderItems, pointLights);
	}

	mat4 Scene::GetVMatrix(const Transform& cameraTransform)
	{
		const vec3 right = cameraTransform.Right();
		const vec3 up = cameraTransform.Up();
		const vec3 forward = cameraTransform.Forward();

		return mat4(
			right.x, right.y, right.z, -dot(right, cameraTransform.position),
			up.x, up.y, up.z, -dot(up, cameraTransform.position),
			forward.x, forward.y, forward.z, -dot(forward, cameraTransform.position),
			0.0f, 0.0f, 0.0f, 1.0f
		);
	}

	Entity Scene::NewEntity(std::string name) {
		if (m_IterationDepth != 0) {
			throw std::logic_error("Cannot create entities during Scene::Each; apply structural changes afterward.");
		}
		EntityID i;
		bool recycled = !m_RecycledEntityIDs.empty();
		if (!recycled) {
			if (m_Generations.size() >= std::numeric_limits<EntityID>::max()) {
				throw std::length_error("Scene entity ID limit reached.");
			}
			i = static_cast<EntityID>(m_Generations.size());
			m_Generations.push_back(0);
			try {
				m_Hierarchy.emplace_back(std::in_place);
			}
			catch (...) {
				m_Generations.pop_back();
				throw;
			}
		}
		else
		{
			i = m_RecycledEntityIDs.back();
			m_RecycledEntityIDs.pop_back();
			m_Hierarchy[i].emplace();
		}
		Entity e{ i, m_Generations[i] };

		try {
			AddComponent<NameTag>(e, std::move(name));
		}
		catch (...) {
			for (std::unique_ptr<IComponentStorage>& storage : m_ComponentStorages) {
				if (storage) { storage->Remove(i); }
			}
			m_Hierarchy[i].reset();
			if (recycled) { m_RecycledEntityIDs.push_back(i); }
			else {
				m_Hierarchy.pop_back();
				m_Generations.pop_back();
			}
			throw;
		}
		Log::Info("New entity: ID %u, Gen %u", i, m_Generations[i]);
		return e;
	}

	bool Scene::SetParent(Entity child, std::optional<Entity> parent)
	{
		if (m_IterationDepth != 0 || !IsAlive(child) || (parent && !IsAlive(*parent))) { return false; }
		if (!TryGetComponent<Transform>(child) || (parent && !TryGetComponent<Transform>(*parent))) { return false; }
		// Walking ancestors is enough: attaching below a descendant would create a cycle.
		for (std::optional<Entity> ancestor = parent; ancestor; ancestor = m_Hierarchy[ancestor->GetID()]->parent) {
			if (*ancestor == child) { return false; }
		}
		HierarchyNode& node = *m_Hierarchy[child.GetID()];
		if (node.parent == parent) { return true; }
		// Allocate first, so allocation failure leaves the original relationship intact.
		if (parent) { m_Hierarchy[parent->GetID()]->children.push_back(child); }
		if (node.parent) { std::erase(m_Hierarchy[node.parent->GetID()]->children, child); }
		node.parent = parent;
		return true;
	}

	std::optional<Entity> Scene::GetParent(Entity entity) const
	{
		return IsAlive(entity) ? m_Hierarchy[entity.GetID()]->parent : std::nullopt;
	}

	std::span<const Entity> Scene::GetChildren(Entity entity) const
	{
		if (!IsAlive(entity)) { return {}; }
		return m_Hierarchy[entity.GetID()]->children;
	}

	std::vector<Entity> Scene::GetRoots() const
	{
		std::vector<Entity> roots;
		for (size_t i = 0; i < m_Hierarchy.size(); ++i) {
			if (m_Hierarchy[i] && !m_Hierarchy[i]->parent) {
				roots.push_back(Entity(static_cast<EntityID>(i), m_Generations[i]));
			}
		}
		return roots;
	}

	void Scene::UpdateWorldTransforms()
	{
		std::vector<Entity> pending = GetRoots();
		// Stack traversal visits roots in ascending entity-ID order.
		std::reverse(pending.begin(), pending.end());
		const ComponentStorage<Transform>* transforms = TryGetStorage<Transform>();
		if (!transforms) { return; }
		while (!pending.empty()) {
			Entity entity = pending.back();
			pending.pop_back();
			// Nonspatial entities cannot contribute transforms or act as spatial parents.
			if (!transforms->Has(entity.GetID())) { continue; }
			HierarchyNode& node = *m_Hierarchy[entity.GetID()];
			mat4 localMatrix = transforms->Get(entity.GetID()).GetMMatrix();
			node.worldMatrix = node.parent ? mul(m_Hierarchy[node.parent->GetID()]->worldMatrix, localMatrix) : localMatrix;
			pending.insert(pending.end(), node.children.rbegin(), node.children.rend());
		}
	}

	std::optional<mat4> Scene::GetWorldMatrix(Entity entity) const
	{
		if (!TryGetComponent<Transform>(entity)) { return std::nullopt; }
		return m_Hierarchy[entity.GetID()]->worldMatrix;
	}

	bool Scene::DestroyEntity(Entity entity)
	{
		if (m_IterationDepth != 0 || !IsAlive(entity)) { return false; }
		// Collect before modifying storage. Reversing this order destroys children first.
		std::vector<Entity> subtree{ entity };
		for (size_t i = 0; i < subtree.size(); ++i) {
			const std::vector<Entity>& children = m_Hierarchy[subtree[i].GetID()]->children;
			subtree.insert(subtree.end(), children.begin(), children.end());
		}
		if (m_RecycledEntityIDs.capacity() - m_RecycledEntityIDs.size() < subtree.size()) {
			m_RecycledEntityIDs.reserve(std::max(m_RecycledEntityIDs.size() + subtree.size(), m_RecycledEntityIDs.capacity() * 2));
		}
		std::optional<Entity> parent = m_Hierarchy[entity.GetID()]->parent;
		if (parent) { std::erase(m_Hierarchy[parent->GetID()]->children, entity); }
		for (std::vector<Entity>::reverse_iterator it = subtree.rbegin(); it != subtree.rend(); ++it) {
			for (std::unique_ptr<IComponentStorage>& storage : m_ComponentStorages) {
				if (storage) { storage->Remove(it->GetID()); }
			}
			if (m_MainCamera && *m_MainCamera == *it) { m_MainCamera.reset(); }
			m_Hierarchy[it->GetID()].reset();
			// Retire exhausted slots instead of wrapping and reviving ancient handles.
			if (m_Generations[it->GetID()] != std::numeric_limits<EntityGeneration>::max()) {
				++m_Generations[it->GetID()];
				m_RecycledEntityIDs.push_back(it->GetID());
			}
			Log::Info("Destroyed entity: ID %u, Gen %u", it->GetID(), it->GetGeneration());
		}
		return true;
	}
}
