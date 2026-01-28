#pragma once

#include "Vanguard/Core/KeyCodes.h"
#include "Vanguard/Core/MouseCodes.h"

namespace Vanguard::platform
{
    class Window;
}

namespace Vanguard::core
{

    class Input
    {

    public:
        static void Init(platform::Window *window);

        // Keyboard
        static bool IsKeyPressed(int keycode);

        // Mouse
        static bool IsMouseButtonPressed(int button);
        static float GetMouseX();
        static float GetMouseY();

    private:
        static platform::Window *s_Window;
    };

}