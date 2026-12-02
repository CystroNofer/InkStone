#include "pch.h"

#include "Renderer.h"
#include "GraphicsDevice.h"

namespace NXTN {
	std::unique_ptr<Renderer> Renderer::s_Renderer = nullptr;

	void Renderer::Init()
	{
		if (!GraphicsDevice::Init())
		{
			Log::Warning("Renderer initialization failed");
			return;
		}

		s_Renderer.reset(GraphicsDevice::Get()->CreateRenderer());
	}

	void Renderer::Shutdown()
	{
		s_Renderer.reset();
	}

	void Renderer::SetCameraPosition(const vec3& position)
	{
		if (!s_Renderer)
		{
			Log::Warning("Renderer not initialized");
			return;
		}
		s_Renderer->SetCameraPositionImpl(position);
	}

	void Renderer::SetVPMatrix(const mat4& vpMatrix)
	{
		if (!s_Renderer)
		{
			Log::Warning("Renderer not initialized");
			return;
		}
		s_Renderer->SetVPMatrixImpl(vpMatrix);
	}

	void Renderer::DrawMesh(
		std::vector<RenderItem>& renderItems,
		std::vector<PointLightSourceData>& pointLights
	)
	{
		if (!s_Renderer)
		{
			Log::Warning("Renderer not initialized");
			return;
		}
		s_Renderer->DrawMeshImpl(renderItems, pointLights);
	}

	void Renderer::ResizeViewport(int width, int height)
	{
		if (!s_Renderer)
		{
			Log::Warning("Renderer not initialized");
			return;
		}
		s_Renderer->ResizeViewportImpl(width, height);
	}

	void Renderer::SetClearColor(float r, float g, float b)
	{
		if (!s_Renderer)
		{
			Log::Warning("Renderer not initialized");
			return;
		}
		s_Renderer->SetClearColorImpl(r, g, b);
	}

	void Renderer::ClearFrameBuffer()
	{
		if (!s_Renderer)
		{
			Log::Warning("Renderer not initialized");
			return;
		}
		s_Renderer->ClearFrameBufferImpl();
	}
}
