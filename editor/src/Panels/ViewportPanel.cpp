#include "Panels/ViewportPanel.h"
#include "Vanguard/Core/Renderer.h"
#include <imgui.h>

namespace Vanguard::editor
{

    ViewportPanel::ViewportPanel(core::RenderingSubsystem* renderingSubsystem, core::UISubsystem* uiSubsystem)
        : m_RenderingSubsystem(renderingSubsystem), m_UISubsystem(uiSubsystem)
    {
    }

    ViewportPanel::~ViewportPanel()
    {
        // No manual cleanup needed for textures registered with UI subsystem (handled by backend or loose descriptors)
        // Ideally we should Unregister, but for now we rely on simple replacement
    }

    void ViewportPanel::OnRender()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse);
        ImGui::PopStyleVar();
        
        // Get the available size in the viewport window
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();
        
        if (m_RenderingSubsystem && m_RenderingSubsystem->GetRenderer())
        {
            
            if (viewportSize.x > 0 && viewportSize.y > 0)
            {
                // Deferred: safe to call mid-frame, resize happens at start of NEXT frame
                m_RenderingSubsystem->RequestViewportResize((int)viewportSize.x, (int)viewportSize.y);
            }

            // Get the texture from the renderer
            nvrhi::TextureHandle texture = m_RenderingSubsystem->GetRenderer()->GetOutputTexture();

            if (texture && m_UISubsystem)
            {
                // Register texture with UI backend (creates descriptor set or handle)
                ImTextureID textureID = m_UISubsystem->RegisterTexture(texture);
                
                if (textureID)
                {
                    // Display Image - it will be stretched to fit the viewport
                    ImGui::Image(textureID, viewportSize);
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
