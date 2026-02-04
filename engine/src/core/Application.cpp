#include "Vanguard/Core/Application.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/EventDispatcher.h"
#include "Vanguard/Core/Events/WindowEvent.h"
#include "Vanguard/Core/ImGuiContext.h"

#include "Vanguard/Core/Input.h"
#include "Vanguard/Core/Time.h"

namespace Vanguard::core
{

    Application::Application()
    {
        // Create the application window
        m_Window = platform::Window::Create();

        // Initialize Input system with shared window reference
        Input::Init(m_Window);

        // Set the event callback for the window
        m_Window->SetEventCallback([this](Event &e)
                                   { this->OnEvent(e); });

        // Initialize ImGui for this window
        ImGuiContext::Init(*m_Window);
    }

    Application::~Application() {
        // Cleanup ImGui
        ImGuiContext::Shutdown();
    };

    void Application::Run()
    {
        while (m_Running)
        {
            float time = Time::GetTime();

            Timestep timestep = time - m_LastFrameTime;

            m_LastFrameTime = time;

            // Update all layers
            for (const auto& layer : m_LayerStack)
            {
                layer->OnUpdate(timestep);
            }

            // Begin ImGui frame
            ImGuiContext::BeginFrame(*m_Window);
            
            // Let all layers render their ImGui content
            for (const auto& layer : m_LayerStack)
            {
                layer->OnImGuiRender();
            }
            
            // End ImGui frame
            ImGuiContext::EndFrame();

            m_Window->OnUpdate();
        }
    }

    void Application::OnEvent(Event &e)
    {
        VG_CORE_INFO("{0}", e.ToString());

        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowCloseEvent>([this](WindowCloseEvent &)
                                              {
            m_Running = false;
            return true; });

        // Propagate the event to layers with exception safety
        for (auto it = m_LayerStack.rbegin(); it != m_LayerStack.rend(); ++it)
        {
            try {
                (*it)->OnEvent(e);
                if (e.Handled)
                    break;
            } catch (const std::exception& ex) {
                VG_CORE_ERROR("Exception in layer event handling: {0}", ex.what());
            } catch (...) {
                VG_CORE_ERROR("Unknown exception in layer event handling");
            }
        }
    }

}
