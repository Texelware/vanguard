#include "Panels/ViewportPanel.h"
#include "Vanguard/Core/Renderer.h"
#include <imgui.h>
#include <backends/imgui_impl_vulkan.h>
#include <vulkan/vulkan.hpp>
#include "Vanguard/Platform/GraphicsContext.h"
#include <nvrhi/nvrhi.h>
#include <algorithm>

namespace Vanguard::editor
{

    ViewportPanel::ViewportPanel(core::RenderingSubsystem* renderingSubsystem)
        : m_RenderingSubsystem(renderingSubsystem)
    {
    }

    ViewportPanel::~ViewportPanel()
    {
        // Cleanup Vulkan resources
        if (m_RenderingSubsystem && m_RenderingSubsystem->GetGraphicsContext())
        {
            auto* device = static_cast<VkDevice>(m_RenderingSubsystem->GetGraphicsContext()->GetDevice());
            
            if (m_ViewportSampler != VK_NULL_HANDLE)
            {
                vkDestroySampler(device, m_ViewportSampler, nullptr);
                m_ViewportSampler = VK_NULL_HANDLE;
            }

            // Release all pending descriptor sets
            // Note: ImGui_ImplVulkan_Shutdown likely destroys the pool, so removing textures might not be strictly necessary
            // if we are shutting down completely. But to be clean we should try.
            // If ImGui is already managed by UISubsystem, we assume it's still alive or handles pool destruction.
            for (const auto& pending : m_PendingReleases)
            {
                ImGui_ImplVulkan_RemoveTexture(pending.Set);
            }
            m_PendingReleases.clear();

            if (m_CurrentDescriptorSet != VK_NULL_HANDLE)
            {
                 ImGui_ImplVulkan_RemoveTexture(m_CurrentDescriptorSet);
                 m_CurrentDescriptorSet = VK_NULL_HANDLE;
            }
        }

        // Release NVRHI texture reference
        m_LastTexture = nullptr; 
    }

    void ViewportPanel::OnRender()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse);
        ImGui::PopStyleVar();
        
        // Update Frame Index
        m_FrameIndex++;

        // Process Deferred Release Queue
        // Release descriptor sets that are older than 3 frames (safe for MAX_FRAMES_IN_FLIGHT)
        for (auto it = m_PendingReleases.begin(); it != m_PendingReleases.end(); )
        {
            if (m_FrameIndex > it->FrameIndex + 3)
            {
                ImGui_ImplVulkan_RemoveTexture(it->Set);
                it = m_PendingReleases.erase(it);
            }
            else
            {
                ++it;
            }
        }

        // Get the available size in the viewport window
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();
        
        if (m_RenderingSubsystem && m_RenderingSubsystem->GetRenderer())
        {
            // Resize renderer if viewport size changed
            if (viewportSize.x > 0 && viewportSize.y > 0)
            {
                m_RenderingSubsystem->GetRenderer()->Resize((int)viewportSize.x, (int)viewportSize.y);
            }

            // Get the texture from the renderer
            nvrhi::TextureHandle texture = m_RenderingSubsystem->GetRenderer()->GetOutputTexture();

            if (texture)
            {
                // Retrieve native Vulkan ImageView from NVRHI texture
                auto nativeView = texture->getNativeView(nvrhi::ObjectTypes::VK_ImageView);
                VkImageView imageView = (VkImageView)nativeView.integer;
                
                if (imageView)
                {
                    // Create Sampler if needed (once)
                    if (m_ViewportSampler == VK_NULL_HANDLE)
                    {
                        auto* device = static_cast<VkDevice>(m_RenderingSubsystem->GetGraphicsContext()->GetDevice());
                        
                        VkSamplerCreateInfo samplerInfo = {};
                        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
                        samplerInfo.magFilter = VK_FILTER_LINEAR;
                        samplerInfo.minFilter = VK_FILTER_LINEAR;
                        samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
                        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
                        samplerInfo.maxAnisotropy = 1.0f;
                        samplerInfo.minLod = 0.0f;
                        samplerInfo.maxLod = 1.0f;
                        samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;

                        vkCreateSampler(device, &samplerInfo, nullptr, &m_ViewportSampler);
                    }

                    // Recreate Descriptor Set if texture changed (e.g. after Resize)
                    if (m_CurrentDescriptorSet == VK_NULL_HANDLE || m_LastTexture != texture)
                    {
                        // If we have an existing set, schedule it for release
                        if (m_CurrentDescriptorSet != VK_NULL_HANDLE)
                        {
                            m_PendingReleases.push_back({ m_CurrentDescriptorSet, m_FrameIndex });
                        }

                        // Create new descriptor set
                         m_CurrentDescriptorSet = ImGui_ImplVulkan_AddTexture(
                            m_ViewportSampler, 
                            imageView, 
                            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
                        );
                        m_LastTexture = texture;
                    }

                    // Display Image
                    ImGui::Image((ImTextureID)m_CurrentDescriptorSet, viewportSize);
                }
            }
        }
        else
        {
             ImGui::Text("No Renderer Connected");
        }
        
        ImGui::End();
    }
}
