#include "Vanguard/Core/UI/VulkanImGuiBackend.h"
#include "Vanguard/Core/Log.h"
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>
#include <vulkan/vulkan.h>

namespace Vanguard::core
{
    void VulkanImGuiBackend::Init(GLFWwindow* window, platform::GraphicsContext* context)
    {
        m_Context = dynamic_cast<platform::VulkanContext*>(context);
        
        if (!m_Context)
        {
            VG_CORE_ERROR("VulkanImGuiBackend: Invalid context passed! Expected VulkanContext.");
            return;
        }

        // Initialize ImGui for GLFW
        ImGui_ImplGlfw_InitForVulkan(window, true);

        ImGui_ImplVulkan_InitInfo init_info = {};
        init_info.Instance = m_Context->GetInstance();
        init_info.PhysicalDevice = m_Context->GetPhysicalDevice();
        init_info.Device = m_Context->GetVulkanDevice();
        init_info.QueueFamily = m_Context->GetGraphicsQueueFamilyIndex();
        init_info.Queue = m_Context->GetGraphicsQueue();
        init_info.PipelineCache = VK_NULL_HANDLE;
        init_info.DescriptorPool = m_Context->GetDescriptorPool();
        init_info.MinImageCount = m_Context->GetMinImageCount();
        init_info.ImageCount = m_Context->GetImageCount();
        init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
        init_info.Allocator = nullptr;
        init_info.CheckVkResultFn = nullptr; // TODO: Add error check function

        // Configure pipeline info
        init_info.PipelineInfoMain.RenderPass = m_Context->GetRenderPass(); 
        
        
        // Create a default sampler for UI textures
        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.maxAnisotropy = 1.0f;
        samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        samplerInfo.unnormalizedCoordinates = VK_FALSE;
        samplerInfo.compareEnable = VK_FALSE;
        samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        
        vkCreateSampler(m_Context->GetVulkanDevice(), &samplerInfo, nullptr, &m_Sampler);
        
        ImGui_ImplVulkan_Init(&init_info);
    }

    void VulkanImGuiBackend::Shutdown()
    {
        if (m_Context) m_Context->WaitForIdle();

        // Cleanup Sampler
        if (m_Sampler != VK_NULL_HANDLE) {
            vkDestroySampler(m_Context->GetVulkanDevice(), m_Sampler, nullptr);
            m_Sampler = VK_NULL_HANDLE;
        }

        m_TextureCache.clear(); 

        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
    }

    void VulkanImGuiBackend::NewFrame()
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
    }

    void VulkanImGuiBackend::Render(ImDrawData* drawData)
    {
        ImGui_ImplVulkan_RenderDrawData(drawData, m_Context->GetCurrentCommandBuffer());
    }

    ImTextureID VulkanImGuiBackend::RegisterTexture(nvrhi::TextureHandle texture)
    {
        if (!texture) return (ImTextureID)0;

        auto* texturePtr = texture.Get();
        
        // Retrieve native Vulkan ImageView from NVRHI texture
        auto nativeView = texture->getNativeView(nvrhi::ObjectTypes::VK_ImageView);
        VkImageView imageView = reinterpret_cast<VkImageView>(nativeView.integer);
        
        if (!imageView)
        {
             VG_CORE_ERROR("Failed to get native Vulkan ImageView from NVRHI texture! Integer value: {}", nativeView.integer);
             // Also check Pointer just in case
             if (nativeView.pointer) {
                 VG_CORE_WARN("Native view has pointer value: {}", nativeView.pointer);
             }
             return (ImTextureID)0;
        }

        // Check cache first
        auto it = m_TextureCache.find(texturePtr);
        if (it != m_TextureCache.end())
        {
            // Found in cache. Check if ImageView is still valid.
            if (it->second.second == imageView)
            {
                return (ImTextureID)it->second.first;
            }
            else
            {
                VG_CORE_WARN("Texture cache mismatch! Old View: {}, New View: {}. Recreating descriptor set.", (void*)it->second.second, (void*)imageView);
                
                // Old view is stale (likely destroyed). We MUST NOT free the old descriptor set immediately
                // because it might still be in use by previous frames.
                // For now, we leak the set until shutdown (pool cleared).
                // ImGui_ImplVulkan_RemoveTexture(it->second.first); // Disabled to prevent validation error
                
                m_TextureCache.erase(it);
            }
        }

        // Register with ImGui
        // Use ShaderReadOnlyOptimal layout usually for UI textures
        VkDescriptorSet ds = ImGui_ImplVulkan_AddTexture(m_Sampler, imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        
        // Cache the descriptor set and view
        m_TextureCache[texturePtr] = { ds, imageView };

        return (ImTextureID)ds;
    }
}
