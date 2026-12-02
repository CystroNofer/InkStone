#pragma once

#include "Rendering/Renderer.h"

#include <GLAD/glad.h>
#include <GLFW/glfw3.h>

namespace NXTN {
	class OpenGLRenderer : public Renderer
	{
	public:
		OpenGLRenderer();
		virtual ~OpenGLRenderer() {}

		virtual void SetCameraPositionImpl(const vec3& position) override;
		virtual void SetVPMatrixImpl(const mat4& vpMatrix) override;
		virtual void DrawMeshImpl(
			std::vector<RenderItem>& renderItems,
			std::vector<PointLightSourceData>& pointLights
		) override;

		virtual void ResizeViewportImpl(int width, int height) override;

		virtual void SetClearColorImpl(float r, float g, float b) override;
		virtual void ClearFrameBufferImpl() override;

	private:
		mat4 m_VPMatrix;
		vec3 m_CameraPosition;
	};
}

