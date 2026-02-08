#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/EventDispatcher.h"
#include "Vanguard/Core/Events/WindowEvent.h"

namespace Vanguard::core
{

    void WindowSubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing WindowSubsystem...");
        
        // Instantiate platform-specific window implementation (Windows/Linux/Mac)
        m_Window = platform::Window::Create();
        
        if (!m_Window)
        {
            VG_CORE_ERROR("Failed to create window!");
            return;
        }

        VG_CORE_INFO("Window created successfully");
    }

    void WindowSubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down WindowSubsystem...");
        m_Window.reset();
    }

    void WindowSubsystem::Tick(float DeltaTime)
    {
        // Update window (swap buffers, poll events, etc.)
        if (m_Window)
        {
            m_Window->OnUpdate();
        }
    }

    bool WindowSubsystem::ShouldClose() const
    {
        return m_Window ? m_Window->ShouldClose() : true;
    }

    void WindowSubsystem::SetTitle(const std::string& title)
    {
        if (m_Window)
        {
            m_Window->SetTitle(title);
        }
    }

    std::string WindowSubsystem::GetTitle() const
    {
        return m_Window ? m_Window->GetTitle() : "";
    }

    void WindowSubsystem::OnEvent(Event& e)
    {
        // Convert generic events to typed delegate broadcasts
        EventDispatcher dispatcher(e);

        dispatcher.Dispatch<WindowResizeEvent>([this](WindowResizeEvent& resizeEvent) {
            OnWindowResized.Broadcast(resizeEvent.GetWidth(), resizeEvent.GetHeight());
            return false; // Don't mark as handled
        });

        dispatcher.Dispatch<WindowCloseEvent>([this](WindowCloseEvent& closeEvent) {
            OnWindowClosed.Broadcast();
            return false;
        });

        dispatcher.Dispatch<WindowMovedEvent>([this](WindowMovedEvent& movedEvent) {
            OnWindowMoved.Broadcast(movedEvent.GetX(), movedEvent.GetY());
            return false;
        });
    }

} // namespace Vanguard::core
