#include "Panels/PropertiesPanel.h"
#include "Panels/SceneHierarchyPanel.h"

#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Subsystems/AssetRegistrySubsystem.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"

#include <imgui.h>
#include <glm/gtc/type_ptr.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>
#include <cstring>

namespace Vanguard::editor
{
    PropertiesPanel::PropertiesPanel(SceneHierarchyPanel* sceneHierarchy, core::SubsystemManager* subsystemManager)
        : m_SceneHierarchyPanel(sceneHierarchy), m_SubsystemManager(subsystemManager)
    {
    }

    void PropertiesPanel::OnRender()
    {
        ImGui::Begin("Properties");

        if (m_SceneHierarchyPanel)
        {
            core::Entity selectedEntity = m_SceneHierarchyPanel->GetSelectedEntity();
            if (selectedEntity)
            {
                DrawComponents(selectedEntity);
            }
        }

        ImGui::End();
    }

    void PropertiesPanel::DrawComponents(core::Entity entity)
    {
        if (entity.HasComponent<core::TagComponent>())
        {
            auto& tag = entity.GetComponent<core::TagComponent>().Tag;

            char buffer[256];
            memset(buffer, 0, sizeof(buffer));
            strncpy_s(buffer, tag.c_str(), sizeof(buffer));
            if (ImGui::InputText("Tag", buffer, sizeof(buffer)))
            {
                tag = std::string(buffer);
            }
        }
        
        ImGui::Separator();

        if (entity.HasComponent<core::TransformComponent>())
        {
            if (ImGui::TreeNodeEx((void*)typeid(core::TransformComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Transform"))
            {
                auto& tc = entity.GetComponent<core::TransformComponent>();
                ImGui::DragFloat3("Position", glm::value_ptr(tc.Translation), 0.1f);
                
                glm::vec3 rotation = glm::degrees(tc.Rotation);
                if (ImGui::DragFloat3("Rotation", glm::value_ptr(rotation), 0.1f))
                    tc.Rotation = glm::radians(rotation);
                    
                ImGui::DragFloat3("Scale", glm::value_ptr(tc.Scale), 0.1f);
                
                ImGui::TreePop();
            }
        }

        ImGui::Separator();

        if (entity.HasComponent<core::StaticMeshComponent>())
        {
            if (ImGui::TreeNodeEx((void*)typeid(core::StaticMeshComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Static Mesh Component"))
            {
                auto& smc = entity.GetComponent<core::StaticMeshComponent>();

                // Mesh Asset Reference
                std::string meshName = smc.MeshAsset ? "StaticMesh (Loaded)" : "None";
                ImGui::Text("Mesh Asset");
                ImGui::SameLine();
                ImGui::Button(meshName.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0));
                
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_BROWSER_ITEM"))
                    {
                        std::string virtualPath((const char*)payload->Data);
                        auto* assetRegistry = m_SubsystemManager->GetSubsystem<core::AssetRegistrySubsystem>();
                        auto* assetManager = m_SubsystemManager->GetSubsystem<core::AssetManagerSubsystem>();
                        
                        if (assetRegistry && assetManager)
                        {
                            std::string absolutePath = assetRegistry->ToAbsolutePath(virtualPath).string();
                            auto meshAsset = assetManager->LoadAsset<core::StaticMesh>(absolutePath);
                            if (meshAsset)
                            {
                                smc.MeshAsset = meshAsset;
                                
                                // Reset material overrides based on new mesh
                                smc.MaterialOverrides.clear();
                                if (!smc.MeshAsset->GetSubMeshes().empty())
                                {
                                    smc.MaterialOverrides.resize(smc.MeshAsset->GetSubMeshes().size());
                                }
                            }
                        }
                    }
                    ImGui::EndDragDropTarget();
                }

                // Material Overrides
                if (smc.MeshAsset)
                {
                    const auto& subMeshes = smc.MeshAsset->GetSubMeshes();
                    if (!subMeshes.empty() && ImGui::TreeNodeEx("Materials", ImGuiTreeNodeFlags_DefaultOpen))
                    {
                        if (smc.MaterialOverrides.size() != subMeshes.size())
                            smc.MaterialOverrides.resize(subMeshes.size());

                        for (size_t i = 0; i < subMeshes.size(); i++)
                        {
                            ImGui::PushID((int)i);
                            std::string matName = smc.MaterialOverrides[i] ? "Material (Loaded)" : "Default Material";
                            ImGui::Text("Slot %zu", i);
                            ImGui::SameLine();
                            ImGui::Button(matName.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0));
                            
                            if (ImGui::BeginDragDropTarget())
                            {
                                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_BROWSER_ITEM"))
                                {
                                    std::string virtualPath((const char*)payload->Data);
                                    auto* assetRegistry = m_SubsystemManager->GetSubsystem<core::AssetRegistrySubsystem>();
                                    auto* assetManager = m_SubsystemManager->GetSubsystem<core::AssetManagerSubsystem>();
                                    if (assetRegistry && assetManager)
                                    {
                                        std::string absolutePath = assetRegistry->ToAbsolutePath(virtualPath).string();
                                        auto matAsset = assetManager->LoadAsset<core::Material>(absolutePath);
                                        if (matAsset)
                                        {
                                            smc.MaterialOverrides[i] = matAsset;
                                        }
                                    }
                                }
                                ImGui::EndDragDropTarget();
                            }
                            ImGui::PopID();
                        }
                        ImGui::TreePop();
                    }
                }

                ImGui::TreePop();
            }
        } // End StaticMeshComponent

        ImGui::Separator();

        // ─── Directional Light Component ───
        if (entity.HasComponent<core::DirectionalLightComponent>())
        {
            if (ImGui::TreeNodeEx((void*)typeid(core::DirectionalLightComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Directional Light"))
            {
                auto& dlc = entity.GetComponent<core::DirectionalLightComponent>();
                ImGui::ColorEdit3("Color", glm::value_ptr(dlc.Color));
                ImGui::DragFloat("Intensity", &dlc.Intensity, 0.01f, 0.0f, 20.0f);
                ImGui::Checkbox("Cast Shadows", &dlc.CastShadows);

                if (dlc.CastShadows)
                {
                    ImGui::Indent();
                    ImGui::DragFloat("Shadow Distance", &dlc.ShadowDistance, 1.0f, 5.0f, 200.0f, "%.0f");
                    ImGui::DragFloat("Shadow Bias", &dlc.ShadowBias, 0.0001f, 0.0001f, 0.01f, "%.4f");
                    ImGui::Unindent();
                }

                // Show computed direction (read-only, derived from transform rotation)
                if (entity.HasComponent<core::TransformComponent>())
                {
                    auto& tc = entity.GetComponent<core::TransformComponent>();
                    glm::quat q(tc.Rotation);
                    glm::vec3 dir = glm::normalize(q * glm::vec3(0.0f, 0.0f, -1.0f));
                    ImGui::Text("Direction: (%.2f, %.2f, %.2f)", dir.x, dir.y, dir.z);
                }
                ImGui::TreePop();
            }
        }

        // ─── Point Light Component ───
        if (entity.HasComponent<core::PointLightComponent>())
        {
            if (ImGui::TreeNodeEx((void*)typeid(core::PointLightComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Point Light"))
            {
                auto& plc = entity.GetComponent<core::PointLightComponent>();
                ImGui::ColorEdit3("Color", glm::value_ptr(plc.Color));
                ImGui::DragFloat("Intensity", &plc.Intensity, 0.01f, 0.0f, 20.0f);
                ImGui::DragFloat("Radius", &plc.Radius, 0.1f, 0.1f, 200.0f);
                ImGui::TreePop();
            }
        }

        // ─── Spot Light Component ───
        if (entity.HasComponent<core::SpotLightComponent>())
        {
            if (ImGui::TreeNodeEx((void*)typeid(core::SpotLightComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Spot Light"))
            {
                auto& slc = entity.GetComponent<core::SpotLightComponent>();
                ImGui::ColorEdit3("Color", glm::value_ptr(slc.Color));
                ImGui::DragFloat("Intensity", &slc.Intensity, 0.01f, 0.0f, 20.0f);
                ImGui::DragFloat("Radius", &slc.Radius, 0.1f, 0.1f, 200.0f);
                ImGui::DragFloat("Inner Angle", &slc.InnerAngle, 0.5f, 1.0f, 89.0f);
                ImGui::DragFloat("Outer Angle", &slc.OuterAngle, 0.5f, 1.0f, 89.0f);

                // Ensure outer >= inner
                if (slc.OuterAngle < slc.InnerAngle)
                    slc.OuterAngle = slc.InnerAngle;

                ImGui::Checkbox("Cast Shadows", &slc.CastShadows);

                if (slc.CastShadows)
                {
                    ImGui::Indent();
                    ImGui::DragFloat("Shadow Bias", &slc.ShadowBias, 0.0001f, 0.0001f, 0.01f, "%.4f");
                    ImGui::Unindent();
                }

                // Show computed direction (read-only)
                if (entity.HasComponent<core::TransformComponent>())
                {
                    auto& tc = entity.GetComponent<core::TransformComponent>();
                    glm::quat q(tc.Rotation);
                    glm::vec3 dir = glm::normalize(q * glm::vec3(0.0f, 0.0f, -1.0f));
                    ImGui::Text("Direction: (%.2f, %.2f, %.2f)", dir.x, dir.y, dir.z);
                }
                ImGui::TreePop();
            }
        }

        // ─── Skylight Component ───
        if (entity.HasComponent<core::SkylightComponent>())
        {
            if (ImGui::TreeNodeEx((void*)typeid(core::SkylightComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Skylight"))
            {
                auto& sky = entity.GetComponent<core::SkylightComponent>();
                
                // HDRI Path display + drag-drop
                std::string displayPath = sky.HDRIPath.empty() ? "None (Drag .hdr file)" : sky.HDRIPath;
                ImGui::Text("HDRI");
                ImGui::SameLine();
                ImGui::Button(displayPath.c_str(), ImVec2(ImGui::GetContentRegionAvail().x, 0));
                
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_BROWSER_ITEM"))
                    {
                        std::string virtualPath((const char*)payload->Data);
                        // Only accept .hdr files
                        if (virtualPath.size() >= 4 && virtualPath.substr(virtualPath.size() - 4) == ".hdr")
                        {
                            auto* assetRegistry = m_SubsystemManager->GetSubsystem<core::AssetRegistrySubsystem>();
                            if (assetRegistry)
                            {
                                sky.HDRIPath = assetRegistry->ToAbsolutePath(virtualPath).string();
                            }
                        }
                    }
                    ImGui::EndDragDropTarget();
                }

                // Manual path input
                char pathBuffer[512];
                memset(pathBuffer, 0, sizeof(pathBuffer));
                strncpy_s(pathBuffer, sky.HDRIPath.c_str(), sizeof(pathBuffer));
                if (ImGui::InputText("HDRI Path", pathBuffer, sizeof(pathBuffer), ImGuiInputTextFlags_EnterReturnsTrue))
                {
                    sky.HDRIPath = std::string(pathBuffer);
                }

                ImGui::DragFloat("Intensity", &sky.Intensity, 0.01f, 0.0f, 10.0f);
                ImGui::ColorEdit3("Tint", glm::value_ptr(sky.Tint));
                
                ImGui::TreePop();
            }
        }

        ImGui::Separator();
        
        // Center the button
        float contentWidth = ImGui::GetContentRegionAvail().x;
        float btnWidth = 150.0f;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (contentWidth - btnWidth) * 0.5f);
        
        if (ImGui::Button("Add Component", ImVec2(btnWidth, 30)))
        {
            ImGui::OpenPopup("AddComponentPopup");
        }

        if (ImGui::BeginPopup("AddComponentPopup"))
        {
            if (!entity.HasComponent<core::StaticMeshComponent>())
            {
                if (ImGui::MenuItem("Static Mesh Component"))
                {
                    entity.AddComponent<core::StaticMeshComponent>();
                    ImGui::CloseCurrentPopup();
                }
            }

            ImGui::Separator();

            // Light components — only allow one light type per entity
            bool hasAnyLight = entity.HasComponent<core::DirectionalLightComponent>()
                            || entity.HasComponent<core::PointLightComponent>()
                            || entity.HasComponent<core::SpotLightComponent>()
                            || entity.HasComponent<core::SkylightComponent>();

            if (!hasAnyLight)
            {
                if (ImGui::MenuItem("Directional Light"))
                {
                    entity.AddComponent<core::DirectionalLightComponent>();
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::MenuItem("Point Light"))
                {
                    entity.AddComponent<core::PointLightComponent>();
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::MenuItem("Spot Light"))
                {
                    entity.AddComponent<core::SpotLightComponent>();
                    ImGui::CloseCurrentPopup();
                }
                if (ImGui::MenuItem("Skylight"))
                {
                    entity.AddComponent<core::SkylightComponent>();
                    ImGui::CloseCurrentPopup();
                }
            }
            else
            {
                ImGui::TextDisabled("(Only one light per entity)");
            }

            ImGui::EndPopup();
        }
    }
}

