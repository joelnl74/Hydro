#include "hypch.h"
#include "Application.h"

#include "Hydro/Core/EngineResources.h"
#include "Hydro/Core/Time.h"
#include "Hydro/Asset/AssetManager.h"
#include "Hydro/Physics/PhysicsEngine.h"
#include "Hydro/Renderer/Renderer.h"
#include "Hydro/Renderer/Renderer2D.h"

#include <imgui.h>
#include <thread>
#include <chrono>

namespace Hydro
{
	Application* Application::s_Instance = nullptr;

	Application::Application(const ApplicationSpecification& specification)
		: m_Specification(specification)
	{
		// No engine work here: subsystems start in Init(), which main() calls next.
		s_Instance = this;
	}

	Application::~Application()
	{
		s_Instance = nullptr;
	}

	// Order matters: each subsystem may only use the ones started before it.
	void Application::Init()
	{
		Log::Init();
		HY_CORE_INFO("Starting {0}", m_Specification.Name);

		EngineResources::Init(m_Specification.Resources);

		Time::Init();

		// Before the window, whose callbacks post into it.
		EventDispatcher::Init();

		m_Window = Window::Create();
		m_Window->Init(m_Specification.MainWindow);

		Renderer::Init(*m_Window);

		EventDispatcher& events = EventDispatcher::Get();
		events.Subscribe(EventType::WindowClose, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::WindowResize, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::KeyPressed, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::KeyReleased, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::KeyTyped, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::MouseButtonPressed, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::MouseButtonReleased, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::MouseMoved, HY_BIND_EVENT_FN(Application::OnEvent));
		events.Subscribe(EventType::MouseScrolled, HY_BIND_EVENT_FN(Application::OnEvent));

		AssetManager::Init();

		PhysicsEngine::Init();

		// An overlay, so it sits on top of every application layer.
		m_ImGuiLayer = new ImGuiLayer(m_Specification.ImGui);
		PushOverlay(m_ImGuiLayer);

		HY_CORE_INFO("Engine initialized");
		m_Running = true;

		OnInit();
	}

	// Exactly the reverse of Init.
	void Application::Shutdown()
	{
		m_Running = false;

		OnShutdown();

		// Layers own GPU objects: detach them once the GPU is idle, while the device still exists.
		Renderer::WaitIdle();
		m_LayerStack.Clear();
		m_ImGuiLayer = nullptr;

		PhysicsEngine::Shutdown();

		AssetManager::Shutdown();

		Renderer::Shutdown();

		m_Window->Shutdown();
		m_Window.reset();

		EventDispatcher::Shutdown();

		Time::Shutdown();

		EngineResources::Shutdown();

		// Log last, so every step above can still log.
		HY_CORE_INFO("Engine shut down");
		Log::Shutdown();
	}

	void Application::PushLayer(Layer* layer)
	{
		m_LayerStack.PushLayer(layer);
		layer->OnAttach();
	}

	void Application::PushOverlay(Layer* layer)
	{
		m_LayerStack.PushOverlay(layer);
		layer->OnAttach();
	}

	void Application::Quit(int exitCode)
	{
		m_Running = false;
		m_ExitCode = exitCode;
	}

	void Application::Run()
	{
		while (m_Running)
		{
			Time::BeginFrame();

			Time::BeginPhase(FramePhase::Events);
			m_Window->OnUpdate();
			Time::EndPhase(FramePhase::Events);

			Time::BeginPhase(FramePhase::ImGui);
			m_ImGuiLayer->Begin();
			for (Layer* layer : m_LayerStack)
			{
				layer->OnImGuiRender();
			}
			m_ImGuiLayer->End();
			Time::EndPhase(FramePhase::ImGui);

			Time::BeginPhase(FramePhase::Update);
			const float deltaTime = Time::GetDeltaTime();
			for (Layer* layer : m_LayerStack)
			{
				layer->OnUpdate(deltaTime);
			}
			Time::EndPhase(FramePhase::Update);

			// A minimized window has a 0x0 framebuffer: skip rendering until it is restored.
			if (m_Minimized == false)
			{
				Renderer::RenderFrame();
			}
			else
			{
				Renderer2D::DiscardFrame();
				std::this_thread::sleep_for(std::chrono::milliseconds(16));
			}

			// ImGui requires this every frame, including frames where the renderer skipped drawing.
			Time::BeginPhase(FramePhase::PlatformWindows);
			if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
			{
				ImGui::UpdatePlatformWindows();
				ImGui::RenderPlatformWindowsDefault();
			}
			Time::EndPhase(FramePhase::PlatformWindows);

			Time::EndFrame();
		}
	}

	void Application::OnEvent(Event& e)
	{
		if (e.GetEventType() == EventType::WindowClose)
		{
			// Only stops the loop: main() calls Shutdown() once the frame is done.
			Quit();
		}

		if (e.GetEventType() == EventType::WindowResize)
		{
			WindowResizeEvent& resizeEvent = static_cast<WindowResizeEvent&>(e);

			m_Minimized = resizeEvent.width == 0 || resizeEvent.heigth == 0;
			Renderer::OnWindowResize((uint32_t)resizeEvent.width, (uint32_t)resizeEvent.heigth);
		}

		for (auto it = m_LayerStack.end(); it != m_LayerStack.begin(); )
		{
			(*--it)->OnEvent(e);
		}
	}
}
