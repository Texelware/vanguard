#pragma once

#include <functional>
#include <string>
#include <cstdint>

#include "Vanguard/Core/Event.h"
#include "Vanguard/Core/Base.h"

namespace Vanguard::platform
{

    struct WindowProperties
    {
        std::string title = "Vanguard";
        uint32_t width = 1280;
        uint32_t height = 720;
    };

    using EventCallbackFn = std::function<void(core::Event &)>;

    class Window
    {

    public:
        virtual ~Window() = default;

        virtual void OnUpdate() = 0;
        virtual bool ShouldClose() const = 0;

        virtual void SetEventCallback(const EventCallbackFn &callback) = 0;
        virtual void *GetNativeWindow() const = 0;

        virtual uint32_t GetWidth() const = 0;
        virtual uint32_t GetHeight() const = 0;

        /**
         * @brief Set the window title
         * @param title New window title
         */
        virtual void SetTitle(const std::string& title) = 0;

        /**
         * @brief Get the current window title
         * @return Current window title
         */
        virtual std::string GetTitle() const = 0;

        // Returns Scope for proper ownership transfer
        static Scope<Window> Create(const WindowProperties &props = WindowProperties());
    };

}
