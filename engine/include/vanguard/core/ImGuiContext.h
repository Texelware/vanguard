#pragma once

#include "Vanguard/Platform/Window.h"

namespace Vanguard::core
{
    /**
     * @brief Static utility class for ImGui frame management
     * Handles initialization, frame begin/end, and cleanup for any window
     */
    class ImGuiContext
    {
    public:
        // Delete constructors - purely static class
        ImGuiContext() = delete;
        ImGuiContext(const ImGuiContext&) = delete;
        ImGuiContext& operator=(const ImGuiContext&) = delete;

        /**
         * @brief Initialize ImGui for a specific window
         * @param window The window to bind ImGui to
         */
        static void Init(platform::Window& window);

        /**
         * @brief Cleanup ImGui resources
         */
        static void Shutdown();

        /**
         * @brief Begin a new ImGui frame (call before any ImGui rendering)
         * @param window The window to render to
         */
        static void BeginFrame(platform::Window& window);

        /**
         * @brief End the current ImGui frame (call after all ImGui rendering)
         */
        static void EndFrame();
    };
}
