#include "Vanguard/Core/Input.h"
#include "Vanguard/Platform/Window.h"

#include <GLFW/glfw3.h>

namespace Vanguard::core
{

    platform::Window *Input::s_Window = nullptr;

    void Input::Init(platform::Window *window)
    {
        s_Window = window;
    }

    bool Input::IsKeyPressed(int keycode)
    {
        auto window = static_cast<GLFWwindow *>(s_Window->GetNativeWindow());
        auto state = glfwGetKey(window, keycode);
        return state == GLFW_PRESS || state == GLFW_REPEAT;
    }

    bool Input::IsMouseButtonPressed(int button)
    {
        auto window = static_cast<GLFWwindow *>(s_Window->GetNativeWindow());
        auto state = glfwGetMouseButton(window, button);
        return state == GLFW_PRESS;
    }

    float Input::GetMouseX()
    {
        auto window = static_cast<GLFWwindow *>(s_Window->GetNativeWindow());
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        return static_cast<float>(xpos);
    }

    float Input::GetMouseY()
    {
        auto window = static_cast<GLFWwindow *>(s_Window->GetNativeWindow());
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        return static_cast<float>(ypos);
    }

}