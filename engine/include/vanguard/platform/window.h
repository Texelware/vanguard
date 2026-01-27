#pragma once

#include <string>
#include <cstdint>

namespace Vanguard::platform
{

    struct WindowProperties {
        std::string title = "Vanguard";
        uint32_t width = 1280;
        uint32_t height = 720;
    };

    class Window {

        public:
            virtual ~Window() = default;

            virtual void OnUpdate() = 0;
            virtual bool ShouldClose() const = 0;

            static Window* Create(const WindowProperties& props = WindowProperties());
    };

}