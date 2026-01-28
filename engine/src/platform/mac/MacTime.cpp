#include "Vanguard/Core/Time.h"

#include <GLFW/glfw3.h>

namespace Vanguard::core {
    float Time::GetTime() {
        return (float)glfwGetTime();
    }
}
