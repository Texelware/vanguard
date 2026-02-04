#include "Vanguard/Core/Input.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Log.h"

#include <GLFW/glfw3.h>

namespace Vanguard::core
{

    std::weak_ptr<platform::Window> Input::s_Window;

    void Input::Init(const Ref<platform::Window>& window)
    {
        s_Window = window;
    }

    Ref<platform::Window> Input::GetWindow()
    {
        auto window = s_Window.lock();
        if (!window)
        {
            VG_CORE_ERROR("Input system: Window reference is invalid!");
        }
        return window;
    }

    bool Input::IsKeyPressed(int keycode)
    {
        auto window = GetWindow();
        if (!window) return false;

        auto glfwWindow = static_cast<GLFWwindow *>(window->GetNativeWindow());
        auto state = glfwGetKey(glfwWindow, keycode);
        return state == GLFW_PRESS || state == GLFW_REPEAT;
    }

    bool Input::IsMouseButtonPressed(int button)
    {
        auto window = GetWindow();
        if (!window) return false;

        auto glfwWindow = static_cast<GLFWwindow *>(window->GetNativeWindow());
        auto state = glfwGetMouseButton(glfwWindow, button);
        return state == GLFW_PRESS;
    }

    float Input::GetMouseX()
    {
        auto window = GetWindow();
        if (!window) return 0.0f;

        auto glfwWindow = static_cast<GLFWwindow *>(window->GetNativeWindow());
        double xpos, ypos;
        glfwGetCursorPos(glfwWindow, &xpos, &ypos);
        return static_cast<float>(xpos);
    }

    float Input::GetMouseY()
    {
        auto window = GetWindow();
        if (!window) return 0.0f;

        auto glfwWindow = static_cast<GLFWwindow *>(window->GetNativeWindow());
        double xpos, ypos;
        glfwGetCursorPos(glfwWindow, &xpos, &ypos);
        return static_cast<float>(ypos);
    }

}