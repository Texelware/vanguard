#pragma once

#include "Vanguard/Platform/GraphicsContext.h"
#include <backends/imgui_impl_glfw.h>
#include <nvrhi/nvrhi.h>
#include <imgui.h> // For ImTextureID

struct ImDrawData;
struct GLFWwindow;

namespace Vanguard::core
{
    /**
     * @brief Abstract base class for ImGui render backends (Vulkan, DX12, etc.)
     */
    class ImGuiBackend
    {
    public:
        virtual ~ImGuiBackend() = default;

        virtual void Init(GLFWwindow* window, platform::GraphicsContext* context) = 0;
        virtual void Shutdown() = 0;
        virtual void NewFrame() = 0;
        virtual void Render(ImDrawData* drawData) = 0;
        
        // Texture Bridge
        virtual ImTextureID RegisterTexture(nvrhi::TextureHandle texture) = 0;
        virtual bool IsInitialized() const = 0;
    };
}
