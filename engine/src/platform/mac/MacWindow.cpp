#include <iostream>
#include <memory>
#include <stdexcept>
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Platform/GLFWContext.h"
#include "Vanguard/Core/Base.h"

#include "Vanguard/Core/Events/WindowEvent.h"
#include "Vanguard/Core/Events/InputEvent.h"
#include "Vanguard/Core/Log.h"

#include <GLFW/glfw3.h>

namespace Vanguard::platform
{
    // Platform-specific window data to avoid ODR violations
    namespace Mac
    {
        struct WindowData
        {
            std::string Title;
            uint32_t Width, Height;
            EventCallbackFn EventCallback;
        };
    }

    class MacWindow : public Window
    {

    public:
        explicit MacWindow(const WindowProperties &props)
        {
            Init(props);
        }

        ~MacWindow() override
        {
            Shutdown();
        }

        void OnUpdate() override
        {
            glfwPollEvents();
            glfwSwapBuffers(m_Window);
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

        uint32_t GetWidth() const override
        {
            return m_Data.Width;
        }

        uint32_t GetHeight() const override
        {
            return m_Data.Height;
        }

        void SetTitle(const std::string& title) override
        {
            m_Data.Title = title;
            glfwSetWindowTitle(m_Window, title.c_str());
        }

        std::string GetTitle() const override
        {
            return m_Data.Title;
        }

    private:
        void Init(const WindowProperties &props)
        {
            // Get GLFW context singleton (RAII managed, initialized once)
            auto& context = GLFWContext::GetInstance();
            
            if (!context.IsInitialized())
            {
                VG_CORE_ERROR("Failed to initialize GLFW");
                throw std::runtime_error("GLFW initialization failed");
            }

            context.AddReference();

            // macOS requires forward-compatible core profile for OpenGL 3.2+
            // If using Metal/Vulkan in the future, use GLFW_NO_API instead
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
            glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
            glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

            m_Window = glfwCreateWindow(
                props.width,
                props.height,
                props.title.c_str(),
                nullptr,
                nullptr);

            if (!m_Window)
            {
                context.RemoveReference();
                VG_CORE_ERROR("Failed to create GLFW window");
                throw std::runtime_error("GLFW window creation failed");
            }

            glfwMakeContextCurrent(m_Window);

            m_Data.Title = props.title;
            m_Data.Width = props.width;
            m_Data.Height = props.height;

            glfwSetWindowUserPointer(m_Window, &m_Data);

            RegisterCallbacks();
            
            // Start window maximized for professional editor experience
            glfwMaximizeWindow(m_Window);
        }

        void Shutdown()
        {
            if (m_Window)
            {
                glfwDestroyWindow(m_Window);
                m_Window = nullptr;
                
                // Decrement reference count, GLFW terminates when no windows remain
                GLFWContext::GetInstance().RemoveReference();
            }
        }

        void RegisterCallbacks()
        {

            // Window close callback
            glfwSetWindowCloseCallback(m_Window, [](GLFWwindow *window)
                                       {
                                           auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));
                                           
                                           if(data && data->EventCallback) {
                                               core::WindowCloseEvent event;
                                               data->EventCallback(event); 
                                           } });

            // Window resize callback
            glfwSetWindowSizeCallback(m_Window, [](GLFWwindow *window, int width, int height)
                                      {
                                          auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));
                                          
                                          if(data) {
                                              data->Width = width;
                                              data->Height = height;

                                              if(data->EventCallback) {
                                                  core::WindowResizeEvent event(width, height);
                                                  data->EventCallback(event);
                                              }
                                          } });

            // Window interaction callbacks
            glfwSetWindowFocusCallback(m_Window, [](GLFWwindow *window, int focused)
                                       {
                                           auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));

                                           if (data && data->EventCallback)
                                           {
                                               if (focused)
                                               {
                                                   core::WindowFocusEvent event;
                                                   data->EventCallback(event);
                                               }
                                               else
                                               {
                                                   core::WindowLostFocusEvent event;
                                                   data->EventCallback(event);
                                               }
                                           } });

            glfwSetWindowPosCallback(m_Window, [](GLFWwindow *window, int xpos, int ypos)
                                     {
                                         auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));

                                         if (data && data->EventCallback)
                                         {
                                             core::WindowMovedEvent event(xpos, ypos);
                                             data->EventCallback(event);
                                         } });

            // Keyboard input
            glfwSetKeyCallback(m_Window, [](GLFWwindow *window, int key, int scancode, int action, int mods)
                               {

                    auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));
                    
                    if(data && data->EventCallback) {
                        switch (action) {
                            case GLFW_PRESS: {
                                core::KeyPressedEvent event(key, 0);
                                data->EventCallback(event);
                                break;
                            }
                            case GLFW_RELEASE: {
                                core::KeyReleasedEvent event(key);
                                data->EventCallback(event);
                                break;
                            }
                            case GLFW_REPEAT: {
                                core::KeyPressedEvent event(key, 1);
                                data->EventCallback(event);
                                break;
                            }
                        } 
                    } });

            // Character input
            glfwSetCharCallback(m_Window, [](GLFWwindow *window, unsigned int codepoint)
                                {
                                        auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));

                                        if(data && data->EventCallback)
                                        {
                                            core::KeyTypedEvent event((int)codepoint);
                                            data->EventCallback(event);
                                        } });

            // Mouse button input
            glfwSetMouseButtonCallback(m_Window,
                                       [](GLFWwindow *window, int button, int action, int mods)
                                       {
                                           auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));

                                           if (data && data->EventCallback)
                                           {
                                               if (action == GLFW_PRESS)
                                               {
                                                   core::MouseButtonPressedEvent event(button);
                                                   data->EventCallback(event);
                                               }
                                               else if (action == GLFW_RELEASE)
                                               {
                                                   core::MouseButtonReleasedEvent event(button);
                                                   data->EventCallback(event);
                                               }
                                           }
                                       });

            // Mouse movement
            glfwSetCursorPosCallback(m_Window, [](GLFWwindow *window, double xpos, double ypos)
                                     {

                    auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));

                    if(data && data->EventCallback) {
                        core::MouseMovedEvent event((float)xpos, (float)ypos);
                        data->EventCallback(event);
                    } });

            // Mouse scroll
            glfwSetScrollCallback(m_Window,
                                  [](GLFWwindow *window, double xOffset, double yOffset)
                                  {
                                      auto* data = static_cast<Mac::WindowData*>(glfwGetWindowUserPointer(window));

                                      if (data && data->EventCallback)
                                      {
                                          core::MouseScrolledEvent event(
                                              static_cast<float>(xOffset),
                                              static_cast<float>(yOffset));

                                          data->EventCallback(event);
                                      }
                                  });
        }

    private:
        GLFWwindow *m_Window = nullptr;
        Mac::WindowData m_Data;
    };

    Scope<Window> Window::Create(const WindowProperties &props)
    {
        return CreateScope<MacWindow>(props);
    }

}