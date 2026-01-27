#include "Vanguard/Core/Application.h"
#include "Vanguard/Platform/Window.h"

namespace Vanguard::core
{

    Application::Application()
    {
        m_Window.reset(platform::Window::Create());
    }

    Application::~Application() = default;

    void Application::Run()
    {
        while (!m_Window->ShouldClose())
        {
            m_Window->OnUpdate();
        }
    }

}