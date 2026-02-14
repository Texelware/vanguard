#pragma once

#include <nvrhi/nvrhi.h>

namespace Vanguard::platform
{
    /**
     * @brief Abstract base class for Graphics Contexts (Vulkan, DX12, etc.)
     * Provides a unified interface for initializing and managing the graphics device.
     */
    class GraphicsContext
    {
    public:
        virtual ~GraphicsContext() = default;

        // Core flow
        virtual void BeginFrame() = 0;
        virtual void EndFrame() = 0;
        virtual void OnWindowResized() = 0;
        virtual void WaitForIdle() = 0;

        // API Agnostic Accessors
        virtual nvrhi::IDevice* GetDevice() = 0;
    };
}
