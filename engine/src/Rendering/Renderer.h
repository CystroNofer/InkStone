#pragma once

#include "Core.h"

#include "Log.h"
#include "APISetting.h"

#include "Mesh.h"
#include "Asset/MaterialManager.h"

namespace NXTN {
	struct RenderItem {
		mat4 mMatrix;
		std::shared_ptr<Mesh> meshPtr;
		Handle<Material> materialHandle;
	};

	struct LightSourceData {
		vec3 positionWS;
		float intensity;
		vec3 color;
	};

	struct PointLightSourceData : public LightSourceData {
		float range;
	};

	class Renderer
	{
	public:
		virtual ~Renderer() {}

		// Static
		static void SetCameraPosition(const vec3& position);
		static void SetVPMatrix(const mat4& vpMatrix);
		static void DrawMesh(
			std::vector<RenderItem>& renderItems,
			std::vector<PointLightSourceData>& pointLights
		);

		static void ResizeViewport(int width, int height);

		static void SetClearColor(float r, float g, float b);
		static void ClearFrameBuffer();

		static void Init();
		static void Shutdown();

	protected:
		// Virtual
		virtual void SetCameraPositionImpl(const vec3& position) = 0;
		virtual void SetVPMatrixImpl(const mat4& vpMatrix) = 0;
		virtual void DrawMeshImpl(
			std::vector<RenderItem>& renderItems,
			std::vector<PointLightSourceData>& pointLights
		) = 0;

		virtual void ResizeViewportImpl(int width, int height) = 0;

		virtual void SetClearColorImpl(float r, float g, float b) = 0;
		virtual void ClearFrameBufferImpl() = 0;

		//static inline bool Initialized() { return s_Renderer != nullptr; }

	private:
		static std::unique_ptr<Renderer> s_Renderer;
	};
}