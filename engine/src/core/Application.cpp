#include "Vanguard/Core/Application.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/EventDispatcher.h"
#include "Vanguard/Core/Events/WindowEvent.h"

#include "Vanguard/Core/Input.h"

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

    Application::~Application() = default;

    void Application::Run()
    {
        while (m_Running)
        {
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
    }

}
