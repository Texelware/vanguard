#pragma once

#include "Vanguard/Core/UIPanel.h"
#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Scene.h"
#include "Vanguard/Core/Entity.h"

namespace Vanguard::editor
{
    class SceneHierarchyPanel : public core::UIPanel
    {
    public:
        SceneHierarchyPanel() = default;
        SceneHierarchyPanel(const Ref<core::Scene>& context);

        void SetContext(const Ref<core::Scene>& context);
        
        core::Entity GetSelectedEntity() const { return m_SelectionContext; }
        void SetSelectedEntity(core::Entity entity);

        void OnRender() override;
        const char* GetPanelName() const override { return "SceneHierarchy"; }

    private:
        void DrawEntityNode(core::Entity entity);

    private:
        Ref<core::Scene> m_Context;
        core::Entity m_SelectionContext;
        core::Entity m_RenamingEntity;
        char m_RenameBuffer[256] = { 0 };
    };
}
