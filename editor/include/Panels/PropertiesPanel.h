#pragma once

#include "Vanguard/Core/UIPanel.h"
#include "Vanguard/Core/Entity.h"
#include "Vanguard/Core/SubsystemManager.h"

namespace Vanguard::editor { class SceneHierarchyPanel; }

namespace Vanguard::editor
{
    class PropertiesPanel : public core::UIPanel
    {
    public:
        PropertiesPanel(SceneHierarchyPanel* sceneHierarchy, core::SubsystemManager* subsystemManager);

        void OnRender() override;
        const char* GetPanelName() const override { return "Properties"; }

    private:
        void DrawComponents(core::Entity entity);

    private:
        SceneHierarchyPanel* m_SceneHierarchyPanel = nullptr;
        core::SubsystemManager* m_SubsystemManager = nullptr;
    };
}
