#include "Vanguard/Editor/Layers/EditorLayer.h";

namespace Vanguard::Editor
{

    EditorLayer::EditorLayer()
        : core::Layer("EditorLayer")
    {
    }

    void EditorLayer::OnAttach()
    {
        VG_INFO("EditorLayer Attached");
    }

    void EditorLayer::OnDetach()
    {
        VG_INFO("EditorLayer Detached");
    }

    void EditorLayer::OnUpdate(core::Timestep ts)
    {

    }

    void EditorLayer::OnEvent(core::Event &e)
    {
        if (m_BlockEvents)
        {

            if (e.IsInCategory(Vanguard::core::EventCategory::EventCategoryMouse) ||
                e.IsInCategory(Vanguard::core::EventCategory::EventCategoryKeyboard))
            {
                e.Handled = true;
                VG_INFO("Event Blocked in EditorLayer: {0}", e.ToString());
            }
        }
    }

    void EditorLayer::OnImGuiRender()
    {
    }

}