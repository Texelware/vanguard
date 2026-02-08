#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Log.h"

#include <GLFW/glfw3.h>

namespace Vanguard::core
{

    std::vector<std::type_index> InputSubsystem::GetDependencies() const
    {
        // Declare dependency on WindowSubsystem
        return { DependsOn<WindowSubsystem>() };
    }

    void InputSubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing InputSubsystem...");
        
        // Retrieve WindowSubsystem reference from the dependency injection system
        m_WindowSubsystem = GetDependency<WindowSubsystem>();
        
        if (!m_WindowSubsystem)
        {
            VG_CORE_ERROR("InputSubsystem: Failed to resolve WindowSubsystem dependency!");
        }
    }

    void InputSubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down InputSubsystem...");
        m_WindowSubsystem = nullptr;
    }

    Ref<platform::Window> InputSubsystem::GetWindow()
    {
        if (!m_WindowSubsystem)
        {
            VG_CORE_ERROR("InputSubsystem: WindowSubsystem reference is invalid!");
            return nullptr;
        }
        return m_WindowSubsystem->GetWindow();
    }

    bool InputSubsystem::IsKeyPressed(int keycode)
    {
        auto window = GetWindow();
        if (!window) return false;

        auto glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());
        auto state = glfwGetKey(glfwWindow, keycode);
        return state == GLFW_PRESS || state == GLFW_REPEAT;
    }

    bool InputSubsystem::IsMouseButtonPressed(int button)
    {
        auto window = GetWindow();
        if (!window) return false;

        auto glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());
        auto state = glfwGetMouseButton(glfwWindow, button);
        return state == GLFW_PRESS;
    }

    float InputSubsystem::GetMouseX()
    {
        auto window = GetWindow();
        if (!window) return 0.0f;

        auto glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());
        double xpos, ypos;
        glfwGetCursorPos(glfwWindow, &xpos, &ypos);
        return static_cast<float>(xpos);
    }

    float InputSubsystem::GetMouseY()
    {
        auto window = GetWindow();
        if (!window) return 0.0f;

        auto glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());
        double xpos, ypos;
        glfwGetCursorPos(glfwWindow, &xpos, &ypos);
        return static_cast<float>(ypos);
    }

} // namespace Vanguard::core
