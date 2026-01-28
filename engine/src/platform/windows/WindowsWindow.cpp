#include <iostream>
#include <memory>
#include "Vanguard/Platform/Window.h"

#include "Vanguard/Core/Events/WindowEvent.h"
#include "Vanguard/Core/Events/InputEvent.h"

#include <GLFW/glfw3.h>

namespace Vanguard::platform
{

    struct WindowData
    {
        std::string Title;
        uint32_t Width, Height;
        EventCallbackFn EventCallback;
    };

    class WindowsWindow : public Window
    {

    public:
        explicit WindowsWindow(const WindowProperties &props)
        {
            Init(props);
        }

        ~WindowsWindow() override
        {
            Shutdown();
        }

        void OnUpdate() override
        {
            glfwPollEvents();
        }

        bool ShouldClose() const override
        {
            return glfwWindowShouldClose(m_Window);
        }

        void SetEventCallback(const EventCallbackFn &callback) override
        {
            m_Data.EventCallback = callback;
        }
        void *GetNativeWindow() const override
        {
            return m_Window;
        }

    private:
        void Init(const WindowProperties &props)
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

            m_Data.Title = props.title;
            m_Data.Width = props.width;
            m_Data.Height = props.height;

            glfwSetWindowUserPointer(m_Window, &m_Data);

            RegisterCallbacks();
        }

        void Shutdown()
        {
            glfwDestroyWindow(m_Window);
            glfwTerminate();
        }

        void RegisterCallbacks()
        {

            // Window close callback
            glfwSetWindowCloseCallback(m_Window, [](GLFWwindow *window)
                                       {
                                           auto &data = *(WindowData *)glfwGetWindowUserPointer(window);

                                            if(data.EventCallback) {
                                                core::WindowCloseEvent event;
                                                data.EventCallback(event); 
                                            } });

            // Window resize callback
            glfwSetWindowSizeCallback(m_Window, [](GLFWwindow *window, int width, int height)
                                      {
                                          auto &data = *(WindowData *)glfwGetWindowUserPointer(window);
                                          data.Width = width;
                                          data.Height = height;

                                          if(data.EventCallback) {
                                          core::WindowResizeEvent event(width, height);
                                          data.EventCallback(event);
                                          } });

            // Window interaction callbacks
            glfwSetWindowFocusCallback(m_Window, [](GLFWwindow *window, int focused)
                                       {
                                           auto &data = *(WindowData *)glfwGetWindowUserPointer(window);

                                           if (data.EventCallback)
                                           {
                                               if (focused)
                                               {
                                                   core::WindowFocusEvent event;
                                                   data.EventCallback(event);
                                               }
                                               else
                                               {
                                                   core::WindowLostFocusEvent event;
                                                   data.EventCallback(event);
                                               }
                                           } });

            glfwSetWindowPosCallback(m_Window, [](GLFWwindow *window, int xpos, int ypos)
                                     {
                                         auto &data = *(WindowData *)glfwGetWindowUserPointer(window);

                                         if (data.EventCallback)
                                         {
                                             core::WindowMovedEvent event(xpos, ypos);
                                             data.EventCallback(event);
                                         } });

            // Keyboard input
            glfwSetKeyCallback(m_Window, [](GLFWwindow *window, int key, int scancode, int action, int mods)
                               {

                    auto& data = *(WindowData*)glfwGetWindowUserPointer(window);
                    
                    if(data.EventCallback) {
                    switch (action) {
                        case GLFW_PRESS: {
                            core::KeyPressedEvent event(key, 0);
                            data.EventCallback(event);
                            break;
                        }
                        case GLFW_RELEASE: {
                            core::KeyReleasedEvent event(key);
                            data.EventCallback(event);
                            break;
                        }
                        case GLFW_REPEAT: {
                            core::KeyPressedEvent event(key, 1);
                            data.EventCallback(event);
                            break;
                        }
                    } 
                    } });

            // Character input
            glfwSetCharCallback(m_Window, [](GLFWwindow *window, unsigned int codepoint)
                                {
                                        auto &data = *(WindowData *)glfwGetWindowUserPointer(window);

                                        if(data.EventCallback)
                                        {
                                        core::KeyTypedEvent event((int)codepoint);
                                        data.EventCallback(event);
                                        } });

            // Mouse button input
            glfwSetMouseButtonCallback(m_Window,
                                       [](GLFWwindow *window, int button, int action, int mods)
                                       {
                                           auto &data = *(WindowData *)glfwGetWindowUserPointer(window);

                                           if (data.EventCallback)
                                           {
                                               if (action == GLFW_PRESS)
                                               {
                                                   core::MouseButtonPressedEvent event(button);
                                                   data.EventCallback(event);
                                               }
                                               else if (action == GLFW_RELEASE)
                                               {
                                                   core::MouseButtonReleasedEvent event(button);
                                                   data.EventCallback(event);
                                               }
                                           }
                                       });

            // Mouse movement
            glfwSetCursorPosCallback(m_Window, [](GLFWwindow *window, double xpos, double ypos)
                                     {

                    auto& data = *(WindowData*)glfwGetWindowUserPointer(window);

                    if(data.EventCallback) {
                    core::MouseMovedEvent event((float)xpos, (float)ypos);
                    data.EventCallback(event);
                    } });

            // Mouse scroll
            glfwSetScrollCallback(m_Window,
                                  [](GLFWwindow *window, double xOffset, double yOffset)
                                  {
                                      auto &data = *(WindowData *)glfwGetWindowUserPointer(window);

                                      if (data.EventCallback)
                                      {
                                          core::MouseScrolledEvent event(
                                              static_cast<float>(xOffset),
                                              static_cast<float>(yOffset));

                                          data.EventCallback(event);
                                      }
                                  });
        }

    private:
        GLFWwindow *m_Window;
        WindowData m_Data;
    };

    Window *Window::Create(const WindowProperties &props)
    {
        return new WindowsWindow(props);
    }

}