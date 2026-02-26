#pragma once

#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/Subsystems/WorldSubsystem.h"
#include "EditorCamera.h"
#include <nvrhi/nvrhi.h>
#include <vulkan/vulkan.h>
#include <vector>

namespace Vanguard::editor
{
    class SceneHierarchyPanel;  // Forward declare

    class ViewportPanel : public core::UIPanel
    {
    public:
        ViewportPanel(core::RenderingSubsystem* renderingSubsystem,
                      core::UISubsystem* uiSubsystem,
                      core::InputSubsystem* inputSubsystem,
                      core::WorldSubsystem* worldSubsystem,
                      SceneHierarchyPanel* sceneHierarchyPanel);
        virtual ~ViewportPanel();

        virtual void OnRender() override;
        virtual const char* GetPanelName() const override { return "Viewport"; }

        /** @brief Called each frame BEFORE rendering to update the editor camera. */
        void OnUpdate(float deltaTime);

        /** @brief Returns the EditorCamera so external systems can query its matrices. */
        EditorCamera& GetEditorCamera() { return m_Camera; }

    private:
        core::RenderingSubsystem* m_RenderingSubsystem;
        core::UISubsystem* m_UISubsystem;
        core::InputSubsystem* m_InputSubsystem;
        core::WorldSubsystem* m_WorldSubsystem;
        SceneHierarchyPanel* m_SceneHierarchyPanel;

        EditorCamera m_Camera;
        bool m_ViewportHovered = false;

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

        // ─── Gizmo state ───
        enum class GizmoOperation { Translate, Rotate, Scale };
        GizmoOperation m_CurrentGizmoOperation = GizmoOperation::Translate;

        enum class GizmoSpace { Local, World };
        GizmoSpace m_CurrentGizmoSpace = GizmoSpace::Local;
    };
}
