#include "Panels/PropertiesPanel.h"
#include "Panels/SceneHierarchyPanel.h"

#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Subsystems/AssetRegistrySubsystem.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"

#include <imgui.h>
#include <glm/gtc/type_ptr.hpp>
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
            ImGui::EndPopup();
        }
    }
}
