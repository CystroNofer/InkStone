#include "pch.h"

#include "OpenGLRenderer.h"

namespace NXTN {
	OpenGLRenderer::OpenGLRenderer()
		: m_VPMatrix(1.0f)
	{
		glEnable(GL_BLEND);
		// Blend function: newColor = inColor * a + bgColor * (1 - a)
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
	}

	void OpenGLRenderer::SetCameraPositionImpl(const vec3& position)
	{
		m_CameraPosition = position;
	}

	void OpenGLRenderer::SetVPMatrixImpl(const mat4& vpMatrix)
	{
		// NDC correction from [0, 1] to [-1, 1]
		mat4 ndcCorrection(
			1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 2.0f, -1.0f,
			0.0f, 0.0f, 0.0f, 1.0f
		);

		m_VPMatrix = mul(ndcCorrection, vpMatrix);
	}

	void OpenGLRenderer::DrawMeshImpl(
		std::vector<RenderItem>& renderItems,
		std::vector<PointLightSourceData>& pointLights
	)
	{
		// TODO: Sort with other criterias
		// Sort by material handle to reduce state changes
		std::ranges::sort(
			renderItems,
			[](const RenderItem& left, const RenderItem& right)
			{
				return left.materialHandle.id < right.materialHandle.id;
			}
		);

		for (const RenderItem& item : renderItems)
		{
			if (!item.meshPtr) {
				continue;
			}
			Material* material = MaterialManager::Get(item.materialHandle);
			if (!material) {
				Log::Warning("Invalid material handle (id %u)", item.materialHandle.id);
				continue;
			}
			Shader* shader = ShaderManager::Get(material->GetShaderHandle());
			if (shader == nullptr)
			{
				Log::Warning("Invalid shader handle (Material id %u)", item.materialHandle.id);
				continue;
			}
			std::unordered_set<ShaderRequirementType> requirements = shader->GetRequirements();
			material->Bind();
			if (requirements.contains(ShaderRequirementType::MVP_MATRIX)) {
				shader->SetUniformMat4("NXTN_MATRIX_M", item.mMatrix);
				shader->SetUniformMat4("NXTN_MATRIX_VP", m_VPMatrix);
				shader->SetUniformMat4("NXTN_MATRIX_MVP", mul(m_VPMatrix, item.mMatrix));
			}
			if (requirements.contains(ShaderRequirementType::LIGHT))
			{
				if (pointLights.empty()) {
					shader->SetUniformFloat("NXTN_POINTLIGHT.intensity", 0.0f);
				}
				else {
					const PointLightSourceData& light = pointLights.front();
					shader->SetUniformFloat3("NXTN_POINTLIGHT.positionWS", light.positionWS);
					shader->SetUniformFloat("NXTN_POINTLIGHT.range", light.range);
					shader->SetUniformFloat3("NXTN_POINTLIGHT.color", light.color);
					shader->SetUniformFloat("NXTN_POINTLIGHT.intensity", light.intensity);
				}
			}
			item.meshPtr->Bind();

			glDrawElements(GL_TRIANGLES, item.meshPtr->GetIndexBuffer().GetCount(), GL_UNSIGNED_INT, nullptr);

			item.meshPtr->Unbind();
		}
	}

	void OpenGLRenderer::ResizeViewportImpl(int width, int height)
	{
		glViewport(0, 0, width, height);
	}

	void OpenGLRenderer::SetClearColorImpl(float r, float g, float b)
	{
		glClearColor(r, g, b, 1.0f);
	}

	void OpenGLRenderer::ClearFrameBufferImpl()
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	}
}
