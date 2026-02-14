#pragma once

#include "Vanguard/Core/UI/ImGuiBackend.h"
#include "Vanguard/Platform/Vulkan/VulkanContext.h"
#include <backends/imgui_impl_vulkan.h>
#include <unordered_map>

namespace Vanguard::core
{
    class VulkanImGuiBackend : public ImGuiBackend
    {
    public:
        void Init(GLFWwindow* window, platform::GraphicsContext* context) override;
        void Shutdown() override;
        void NewFrame() override;
        void Render(ImDrawData* drawData) override;
        ImTextureID RegisterTexture(nvrhi::TextureHandle texture) override;
        bool IsInitialized() const override { return true; } // For now assume true if constructed


    private:
        platform::VulkanContext* m_Context = nullptr;
        VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE; 
        
        // Cache for Texture -> ImGui DescriptorSet
        std::unordered_map<nvrhi::ITexture*, std::pair<VkDescriptorSet, VkImageView>> m_TextureCache;
        
        VkSampler m_Sampler = VK_NULL_HANDLE;
    };
}
