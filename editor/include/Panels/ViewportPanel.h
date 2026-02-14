#pragma once

#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include <nvrhi/nvrhi.h>
#include <vulkan/vulkan.h>
#include <vector>

namespace Vanguard::editor
{
    class ViewportPanel : public core::UIPanel
    {
    public:
        ViewportPanel(core::RenderingSubsystem* renderingSubsystem, core::UISubsystem* uiSubsystem);
        virtual ~ViewportPanel();

        virtual void OnRender() override;
        virtual const char* GetPanelName() const override { return "Viewport"; }

    private:
        core::RenderingSubsystem* m_RenderingSubsystem;
        core::UISubsystem* m_UISubsystem;
        
        // Resources for rendering
        VkSampler m_ViewportSampler = VK_NULL_HANDLE;
        VkDescriptorSet m_CurrentDescriptorSet = VK_NULL_HANDLE;
        nvrhi::TextureHandle m_LastTexture = nullptr;

        // Deferred release queue for descriptor sets
        struct PendingRelease
        {
            VkDescriptorSet Set;
            uint64_t FrameIndex;
        };
        std::vector<PendingRelease> m_PendingReleases;
        uint64_t m_FrameIndex = 0;
    };
}
