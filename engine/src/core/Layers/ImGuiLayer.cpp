#include "Vanguard/Core/Layers/ImGuiLayer.h"
#include "Vanguard/Core/Log.h"

#include <imgui.h>

namespace Vanguard::core
{
    ImGuiLayer::ImGuiLayer()
        : Layer("ImGuiLayer")
    {
    }

    void ImGuiLayer::OnAttach()
    {
        VG_INFO("ImGuiLayer Attached");
    }

    void ImGuiLayer::OnDetach()
    {
        VG_INFO("ImGuiLayer Detached");
    }

    void ImGuiLayer::OnUpdate(Timestep ts)
    {
        
    }

    void ImGuiLayer::OnEvent(Event &e)
    {
        // Block events if ImGui wants to capture them
        ImGuiIO &io = ImGui::GetIO();

        if (io.WantCaptureMouse)
        {
            if (e.IsInCategory(EventCategory::EventCategoryMouse))
            {
                e.Handled = true;
            }
        }

        if (io.WantCaptureKeyboard)
        {
            if (e.IsInCategory(EventCategory::EventCategoryKeyboard))
            {
                e.Handled = true;
            }
        }
    }

    void ImGuiLayer::OnImGuiRender()
    {
        if (m_ShowDemoWindow)
        {
            ImGui::ShowDemoWindow(&m_ShowDemoWindow);
        }
    }
}