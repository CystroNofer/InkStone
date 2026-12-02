#pragma once

#include "pch.h"

#include "Core.h"

#include "APISetting.h"
#include "EngineTime.h"
#include "Layer.h"
#include "LayerStack.h"
#include "Log.h"

#include "Asset/MaterialManager.h"
#include "Asset/Model.h"
#include "Asset/ModelLoader.h"
#include "Asset/ShaderManager.h"
#include "Asset/TextureManager.h"

#include "Event/Event.h"
#include "Event/ApplicationEvent.h"
#include "Event/KeyEvent.h"
#include "Event/MouseEvent.h"

#include "ECS/Component.h"
#include "ECS/Entity.h"
#include "ECS/Scene.h"

#include "Gameplay/Component/Camera.h"
#include "Gameplay/Component/NameTag.h"
#include "Gameplay/Component/Renderable.h"
#include "Gameplay/Component/Transform.h"

#include "Gameplay/Component/Light.h"
#include "Gameplay/Component/PointLight.h"

#include "Input/Input.h"

#include "Math/Math.h"

#include "Rendering/FrameBuffer.h"
#include "Rendering/Material.h"
#include "Rendering/Mesh.h"
#include "Rendering/Renderer.h"
#include "Rendering/RenderingDataBuffer.h"
#include "Rendering/Shader.h"
#include "Rendering/Texture.h"
#include "Rendering/VertexArray.h"

#include "UI/UI.h"

#include "Window/Window.h"

#include <imgui.h>
#include <optional>

namespace NXTN {
	class Application
	{
	public:
		Application();
		~Application();

		void Update();

		void Run();

	private:
		Handle<Window> m_WindowHandle;

		bool m_Alive;
		bool m_Minimized;

	private:
		std::shared_ptr<Camera> m_SceneCamera;
		std::shared_ptr<Transform> m_SceneCameraTransform;
		std::shared_ptr<FrameBuffer> m_FrameBuffer;
		//std::shared_ptr<Scene> m_TestScene;
		Handle<Texture2D> m_Texture;
		Handle<Material> m_MaterialHandle;

		vec3 m_CameraTarget = vec3(0.0f);
		float m_CameraYaw = 0.0f;
		float m_CameraPitch = 0.0f;
		float m_CameraDistance = 10.0f;
		bool m_OrbitActive = false;
		bool m_PanActive = false;

		std::unique_ptr<Scene> m_Scene;
		std::optional<Entity> m_SelectedEntity;

		ImGuiID m_DockspaceID;
		ImGuiWindowFlags m_DockSpaceFlag;
		ImGuiWindowFlags m_SubWindowFlag;

		ImVec2 m_ViewportSize;
	};

	//Application* CreateApplication();
}

#ifdef NXTN_PLATFORM_WINDOWS
//extern NXTN::Application* NXTN::CreateApplication();

int main(int argc, char** argv)
{
	//char cwd[MAX_PATH];
	//if (GetCurrentDirectoryA(MAX_PATH, cwd))
	//{
	//	std::cout << "Current Working Directory: " << cwd << std::endl;
	//}

	//NXTN::Application* app = NXTN::CreateApplication();
	NXTN::Application* app = new NXTN::Application();
	app->Run();
	delete app;
}
#endif // NXTN_PLATFORM_WINDOWS
