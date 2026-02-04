#pragma once

#include <GLFW/glfw3.h>
#include <atomic>
#include <memory>

namespace Vanguard::platform
{
    /**
     * @brief RAII wrapper for GLFW initialization/termination
     * Ensures GLFW is initialized only once and properly cleaned up
     * Thread-safe singleton pattern
     */
    class GLFWContext
    {
    public:
        // Delete copy/move constructors and assignment operators
        GLFWContext(const GLFWContext&) = delete;
        GLFWContext& operator=(const GLFWContext&) = delete;
        GLFWContext(GLFWContext&&) = delete;
        GLFWContext& operator=(GLFWContext&&) = delete;

        /**
         * @brief Get the singleton instance
         * @return Reference to the GLFWContext instance
         */
        static GLFWContext& GetInstance()
        {
            static GLFWContext instance;
            return instance;
        }

        /**
         * @brief Check if GLFW was successfully initialized
         * @return true if initialized, false otherwise
         */
        bool IsInitialized() const { return m_Initialized; }

        /**
         * @brief Get the current reference count (number of windows)
         * @return Current reference count
         */
        int GetReferenceCount() const { return m_RefCount.load(); }

        /**
         * @brief Increment reference count (called when creating a window)
         */
        void AddReference()
        {
            m_RefCount++;
        }

        /**
         * @brief Decrement reference count (called when destroying a window)
         * Automatically terminates GLFW when count reaches zero
         */
        void RemoveReference()
        {
            if (--m_RefCount == 0)
            {
                Shutdown();
            }
        }

    private:
        GLFWContext()
        {
            m_Initialized = glfwInit();
            if (!m_Initialized)
            {
                // Error will be handled by caller
                return;
            }
        }

        ~GLFWContext()
        {
            Shutdown();
        }

        void Shutdown()
        {
            if (m_Initialized)
            {
                glfwTerminate();
                m_Initialized = false;
            }
        }

        bool m_Initialized = false;
        std::atomic<int> m_RefCount{0};
    };
}
