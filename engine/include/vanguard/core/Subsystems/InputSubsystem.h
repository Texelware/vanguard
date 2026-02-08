#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/KeyCodes.h"
#include "Vanguard/Core/MouseCodes.h"
#include "Vanguard/Core/Base.h"
#include <vector>
#include <typeindex>

namespace Vanguard::platform
{
    class Window;
}

namespace Vanguard::core
{
    // Forward declaration
    class WindowSubsystem;

    /**
     * @brief Input subsystem for polling keyboard and mouse state
     * 
     * Responsible for:
     * - Polling keyboard state
     * - Polling mouse state and position
     * - Depends on WindowSubsystem for platform window access (auto-resolved)
     */
    class InputSubsystem : public Subsystem
    {
    public:
        InputSubsystem() = default;
        ~InputSubsystem() override = default;

        // Subsystem interface
        void Initialize() override;
        void Shutdown() override;
        int32_t GetTickPriority() const override { return 200; } // After window, before game logic
        const char* GetSubsystemName() const override { return "InputSubsystem"; }

        /**
         * @brief Declare dependencies - automatically resolved by SubsystemManager
         */
        std::vector<std::type_index> GetDependencies() const override;

        // Input polling API
        bool IsKeyPressed(int keycode);
        bool IsMouseButtonPressed(int button);
        float GetMouseX();
        float GetMouseY();

    private:
        WindowSubsystem* m_WindowSubsystem = nullptr;

        Ref<platform::Window> GetWindow();
    };

} // namespace Vanguard::core
