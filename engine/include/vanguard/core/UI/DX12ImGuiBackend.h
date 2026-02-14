#pragma once

#include "Vanguard/Core/UI/ImGuiBackend.h"
#include "Vanguard/Platform/Windows/DX12Context.h"
#include <backends/imgui_impl_dx12.h>
#include <unordered_map>

namespace Vanguard::core
{
    class DX12ImGuiBackend : public ImGuiBackend
    {
    public:
        void Init(GLFWwindow* window, platform::GraphicsContext* context) override;
        void Shutdown() override;
        void NewFrame() override;
        void Render(ImDrawData* drawData) override;
        ImTextureID RegisterTexture(nvrhi::TextureHandle texture) override;
        bool IsInitialized() const override { return m_IsInitialized; }

    private:
        platform::DX12Context* m_Context = nullptr;
        
        // Simple SRV Allocator
        UINT m_SrvDescriptorSize = 0;
        UINT m_CurrentSrvIndex = 1; // Standard Font at 0
        
        std::unordered_map<nvrhi::ITexture*, ImTextureID> m_TextureCache;
        bool m_IsInitialized = false;
    };
}
