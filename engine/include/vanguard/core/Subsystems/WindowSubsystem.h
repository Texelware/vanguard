#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Delegate.h"

// Declare delegate types for window events
VANGUARD_DECLARE_MULTICAST_DELEGATE_TwoParams(FOnWindowResized, uint32_t, uint32_t);
VANGUARD_DECLARE_MULTICAST_DELEGATE(FOnWindowClosed);
VANGUARD_DECLARE_MULTICAST_DELEGATE_TwoParams(FOnWindowMoved, int, int);

namespace Vanguard::core
{
    /**
     * @brief Window subsystem manages the application window
     * 
     * Responsible for:
     * - Creating and managing the platform window
     * - Handling window events
     * - Providing window context to other subsystems
     */
    class WindowSubsystem : public Subsystem
    {
    public:
        WindowSubsystem() = default;
        ~WindowSubsystem() override = default;

        // Subsystem interface
        void Initialize() override;
        void Shutdown() override;
        void Tick(float DeltaTime) override;
        int32_t GetTickPriority() const override { return 100; } // High priority - window updates first
        const char* GetSubsystemName() const override { return "WindowSubsystem"; }

        /**
         * @brief Get the managed window
         */
        Ref<platform::Window>& GetWindow() { return m_Window; }

        /**
         * @brief Check if window should close
         */
        bool ShouldClose() const;

        /**
         * @brief Set the window title
         * @param title New window title
         */
        void SetTitle(const std::string& title);

        /**
         * @brief Get the current window title
         * @return Current window title
         */
        std::string GetTitle() const;

        // ===== Delegates =====
        // Subscribe to these for type-safe window event notifications
        
        /**
         * @brief Called when window is resized
         * Params: width, height
         */
        FOnWindowResized OnWindowResized;

        /**
         * @brief Called when window is closed
         */
        FOnWindowClosed OnWindowClosed;

        /**
         * @brief Called when window is moved
         * Params: x, y
         */
        FOnWindowMoved OnWindowMoved;

    protected:
        /**
         * @brief Handle events and broadcast to delegates
         */
        void OnEvent(Event& e) override;

    private:
        Ref<platform::Window> m_Window;
    };

} // namespace Vanguard::core
