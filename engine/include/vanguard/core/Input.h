#pragma once

#include "Vanguard/Core/KeyCodes.h"
#include "Vanguard/Core/MouseCodes.h"
#include "Vanguard/Core/Base.h"
#include <memory>

namespace Vanguard::platform
{
    class Window;
}

namespace Vanguard::core
{

    /**
     * @brief Input polling system
     * Uses weak_ptr to prevent dangling pointer issues
     */
    class Input
    {

    public:
        static void Init(const Ref<platform::Window>& window);

        // Keyboard
        static bool IsKeyPressed(int keycode);

        // Mouse
        static bool IsMouseButtonPressed(int button);
        static float GetMouseX();
        static float GetMouseY();

    private:
        // Weak pointer prevents circular dependency and dangling pointers
        static std::weak_ptr<platform::Window> s_Window;
        
        // Helper to get valid window pointer
        static Ref<platform::Window> GetWindow();
    };

}