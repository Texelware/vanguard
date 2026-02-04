#include "Vanguard/Editor/Layers/EditorLayer.h";

namespace Vanguard::editor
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

    void EditorLayer::OnUpdate(Vanguard::core::Timestep ts)
    {

    }

    void EditorLayer::OnEvent(Vanguard::core::Event &e)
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