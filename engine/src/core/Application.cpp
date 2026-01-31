#include "Vanguard/Core/Application.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/EventDispatcher.h"
#include "Vanguard/Core/Events/WindowEvent.h"

#include "Vanguard/Core/Input.h"
#include "Vanguard/Core/Time.h"

namespace Vanguard::core
{

    Application::Application()
    {
        // Create the application window
        m_Window.reset(platform::Window::Create());

        // Initialize Input system
        Input::Init(m_Window.get());

        // Set the event callback for the window
        m_Window->SetEventCallback([this](Event &e)
                                   { this->OnEvent(e); });
    }

    Application::~Application() {

    };

    void Application::Run()
    {
        while (m_Running)
        {
            float time = Time::GetTime();

            Timestep timestep = time - m_LastFrameTime;

            m_LastFrameTime = time;

            // Update all layers
            for (Ref<Layer> layer : m_LayerStack)
            {
                layer->OnUpdate(timestep);
            }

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

        // Propagate the event to layers
        for (auto it = m_LayerStack.rbegin(); it != m_LayerStack.rend(); ++it)
        {
            (*it)->OnEvent(e);
            if (e.Handled)
                break;
        }
    }

}
