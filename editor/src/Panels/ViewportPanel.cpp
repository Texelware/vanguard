#include "Panels/ViewportPanel.h"
#include "Panels/SceneHierarchyPanel.h"
#include "Vanguard/Core/Renderer.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Entity.h"
#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Scene.h"

#include <imgui.h>
#include <ImGuizmo.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/matrix_decompose.hpp>

namespace Vanguard::editor
{
    // (Removed GLM DecomposeTransform helper, substituting with ImGuizmo's native decomposition)

    ViewportPanel::ViewportPanel(core::RenderingSubsystem* renderingSubsystem,
                                 core::UISubsystem* uiSubsystem,
                                 core::InputSubsystem* inputSubsystem,
                                 core::WorldSubsystem* worldSubsystem,
                                 SceneHierarchyPanel* sceneHierarchyPanel)
        : m_RenderingSubsystem(renderingSubsystem)
        , m_UISubsystem(uiSubsystem)
        , m_InputSubsystem(inputSubsystem)
        , m_WorldSubsystem(worldSubsystem)
        , m_SceneHierarchyPanel(sceneHierarchyPanel)
    {
    }

    ViewportPanel::~ViewportPanel()
    {
    }

    void ViewportPanel::OnUpdate(float deltaTime)
    {
        // Update the editor camera with current input state.
        // Only processes mouse/keyboard when the viewport is hovered AND right-click is held.
        m_Camera.OnUpdate(deltaTime, m_InputSubsystem, m_ViewportHovered);

        // Push the camera's ViewProjection into the rendering pipeline BEFORE
        // the draw queue is flushed so the GPU sees the correct matrix.
        if (m_RenderingSubsystem)
        {
            m_RenderingSubsystem->SetViewProjection(m_Camera.GetViewProjection());
            m_RenderingSubsystem->SetViewMatrix(m_Camera.GetViewMatrix());
            m_RenderingSubsystem->SetProjectionMatrix(m_Camera.GetProjectionMatrix());
            m_RenderingSubsystem->SetCameraPosition(m_Camera.GetPosition());
        }
    }

    void ViewportPanel::OnRender()
    {
        // ─── Update camera FIRST (before we render the viewport image) ───
        // Uses ImGui's tracked delta time so we don't need to change the UIPanel interface.
        float deltaTime = ImGui::GetIO().DeltaTime;
        OnUpdate(deltaTime);

        // ─── Begin ImGuizmo frame ───
        ImGuizmo::BeginFrame();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse);
        ImGui::PopStyleVar();

        // ─── Hover detection: camera only responds when the viewport is hovered ───
        m_ViewportHovered = ImGui::IsWindowHovered();

        // ─── Gizmo keyboard shortcuts (W = Translate, E = Rotate, R = Scale, Q = Toggle Space) ───
        // Only trigger if we aren't currently flying the camera (Right click is NOT held)
        if (m_ViewportHovered && !ImGuizmo::IsUsing() && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
        {
            if (ImGui::IsKeyPressed(ImGuiKey_W))
                m_CurrentGizmoOperation = GizmoOperation::Translate;
            if (ImGui::IsKeyPressed(ImGuiKey_E))
                m_CurrentGizmoOperation = GizmoOperation::Rotate;
            if (ImGui::IsKeyPressed(ImGuiKey_R))
                m_CurrentGizmoOperation = GizmoOperation::Scale;
            if (ImGui::IsKeyPressed(ImGuiKey_Q))
                m_CurrentGizmoSpace = m_CurrentGizmoSpace == GizmoSpace::Local ? GizmoSpace::World : GizmoSpace::Local;
        }

        // ─── Scroll wheel zoom: works whenever viewport is hovered (no right-click needed) ───
        if (m_ViewportHovered)
        {
            float scrollY = ImGui::GetIO().MouseWheel;
            if (scrollY != 0.0f)
            {
                m_Camera.OnMouseScroll(scrollY);
            }
        }
        
        // Get the available size in the viewport window
        ImVec2 viewportSize = ImGui::GetContentRegionAvail();
        
        if (m_RenderingSubsystem && m_RenderingSubsystem->GetRenderer())
        {
            
            if (viewportSize.x > 0 && viewportSize.y > 0)
            {
                // Deferred: safe to call mid-frame, resize happens at start of NEXT frame
                m_RenderingSubsystem->RequestViewportResize((int)viewportSize.x, (int)viewportSize.y);

                // Keep the camera's aspect ratio in sync with the viewport panel size
                m_Camera.SetViewportSize(viewportSize.x, viewportSize.y);
            }

            // Get the texture from the renderer
            nvrhi::TextureHandle texture = m_RenderingSubsystem->GetRenderer()->GetOutputTexture();

            if (texture && m_UISubsystem)
            {
                // Register texture with UI backend (creates descriptor set or handle)
                ImTextureID textureID = m_UISubsystem->RegisterTexture(texture);
                
                if (textureID)
                {
                    // Record the cursor position before the Image so we can calculate click pos
                    ImVec2 viewportPos = ImGui::GetCursorScreenPos();

                    // Display Image - it will be stretched to fit the viewport
                    ImGui::Image(textureID, viewportSize);

                    // ═══════════════════════════════════════════════
                    // Entity Selection via Left Click (Color ID Picking)
                    // ═══════════════════════════════════════════════
                    if (m_ViewportHovered
                        && ImGui::IsMouseClicked(ImGuiMouseButton_Left)
                        && !ImGuizmo::IsOver()
                        && !ImGuizmo::IsUsing())
                    {
                        ImVec2 mousePos = ImGui::GetMousePos();
                        int mouseX = static_cast<int>(mousePos.x - viewportPos.x);
                        int mouseY = static_cast<int>(mousePos.y - viewportPos.y);

                        if (mouseX >= 0 && mouseY >= 0 
                            && mouseX < (int)viewportSize.x && mouseY < (int)viewportSize.y)
                        {
                            int entityID = m_RenderingSubsystem->ReadPixelEntityID(mouseX, mouseY);
                            
                            if (entityID >= 0 && m_SceneHierarchyPanel && m_WorldSubsystem)
                            {
                                auto scene = m_WorldSubsystem->GetActiveScene();
                                if (scene)
                                {
                                    core::Entity pickedEntity{ static_cast<entt::entity>(entityID), scene.get() };
                                    if (pickedEntity)
                                    {
                                        m_SceneHierarchyPanel->SetSelectedEntity(pickedEntity);
                                    }
                                }
                            }
                            else if (entityID < 0 && m_SceneHierarchyPanel)
                            {
                                // Clicked on empty space — deselect
                                m_SceneHierarchyPanel->SetSelectedEntity({});
                            }
                        }
                    }

                    // ═══════════════════════════════════════════════
                    // ImGuizmo Translation Gizmo
                    // ═══════════════════════════════════════════════
                    if (m_SceneHierarchyPanel && m_WorldSubsystem)
                    {
                        core::Entity selectedEntity = m_SceneHierarchyPanel->GetSelectedEntity();

                        if (selectedEntity && selectedEntity.HasComponent<core::TransformComponent>())
                        {
                            // Setup ImGuizmo to draw inside the viewport window
                            ImGuizmo::SetOrthographic(false);
                            ImGuizmo::SetDrawlist();
                            ImGuizmo::SetRect(viewportPos.x, viewportPos.y, viewportSize.x, viewportSize.y);

                            // Camera matrices
                            const glm::mat4& viewMatrix = m_Camera.GetViewMatrix();
                            const glm::mat4& projMatrix = m_Camera.GetProjectionMatrix();

                            // Entity transform
                            auto& tc = selectedEntity.GetComponent<core::TransformComponent>();
                            glm::mat4 entityTransform = tc.GetTransform();

                            // Map our enum to ImGuizmo operation
                            ImGuizmo::OPERATION op = ImGuizmo::TRANSLATE;
                            switch (m_CurrentGizmoOperation)
                            {
                                case GizmoOperation::Translate: op = ImGuizmo::TRANSLATE; break;
                                case GizmoOperation::Rotate:    op = ImGuizmo::ROTATE;    break;
                                case GizmoOperation::Scale:     op = ImGuizmo::SCALE;     break;
                            }

                            // Map our enum to ImGuizmo mode (space). Scale MUST always be local.
                            ImGuizmo::MODE mode = ImGuizmo::LOCAL;
                            if (m_CurrentGizmoSpace == GizmoSpace::World && m_CurrentGizmoOperation != GizmoOperation::Scale)
                                mode = ImGuizmo::WORLD;

                            // Draw and manipulate
                            ImGuizmo::Manipulate(
                                glm::value_ptr(viewMatrix),
                                glm::value_ptr(projMatrix),
                                op,
                                mode,
                                glm::value_ptr(entityTransform)
                            );

                            // If the user is dragging the gizmo, decompose natively using ImGuizmo
                            if (ImGuizmo::IsUsing())
                            {
                                float translation[3], rotation[3], scale[3];
                                ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(entityTransform), translation, rotation, scale);

                                tc.Translation = glm::vec3(translation[0], translation[1], translation[2]);
                                // ImGuizmo returns rotation in degrees, but our TransformComponent explicitly expects radians!
                                tc.Rotation = glm::radians(glm::vec3(rotation[0], rotation[1], rotation[2]));
                                tc.Scale = glm::vec3(scale[0], scale[1], scale[2]);
                            }
                        }
                    }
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
