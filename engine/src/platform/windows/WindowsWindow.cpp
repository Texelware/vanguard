#include <iostream>
#include <memory>
#include "vanguard/platform/window.h"
#include <GLFW/glfw3.h>

namespace Vanguard::platform
{

    class WindowsWindow : public Window
    {

    public:
        explicit WindowsWindow(const WindowProperties &props)
        {
            if (!glfwInit())
            {
                std::cerr << "Failed to initialize GLFW" << std::endl;
                return;
            }

            glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

            m_Window = glfwCreateWindow(
                props.width,
                props.height,
                props.title.c_str(),
                nullptr,
                nullptr);

            if (!m_Window)
            {
                std::cerr << "Failed to create GLFW window" << std::endl;
            }
        }

        ~WindowsWindow() override
        {
            glfwDestroyWindow(m_Window);
            glfwTerminate();
        }

        void OnUpdate() override
        {
            glfwPollEvents();
        }

        bool ShouldClose() const override
        {
            return glfwWindowShouldClose(m_Window);
        }

    private:
        GLFWwindow *m_Window;
    };

    Window *Window::Create(const WindowProperties &props)
    {
        return new WindowsWindow(props);
    }

}