#include "Panels/SceneHierarchyPanel.h"

#include <imgui.h>
#include "Vanguard/Core/Components.h"
#include <cstring>
#include <glm/gtc/type_ptr.hpp>

namespace Vanguard::editor
{
    using namespace core;

    SceneHierarchyPanel::SceneHierarchyPanel(const Ref<Scene>& context)
    {
        SetContext(context);
    }

    void SceneHierarchyPanel::SetContext(const Ref<Scene>& context)
    {
        m_Context = context;
        m_SelectionContext = {};
    }

    void SceneHierarchyPanel::SetSelectedEntity(Entity entity)
    {
        m_SelectionContext = entity;
    }

    void SceneHierarchyPanel::OnRender()
    {
        ImGui::Begin("Scene Hierarchy");

        if (m_Context)
        {
            // Iterate all entities
            // But we only want to draw ROOT entities (entities with no parent)
            // The recursive DrawEntityNode will handle children.
            
            // We need a way to iterate roots, or iterate all and check if parent is null.
            // Iterating all and checking IsRoot is O(N) which is fine for UI.
            m_Context->GetAllEntitiesWith<IDComponent>().each([&](auto entityID, auto& idComp)
            {
                Entity entity{ entityID, m_Context.get() };
                
                // Only draw if root (no parent)
                if(!entity.HasParent())
                {
                    DrawEntityNode(entity);
                }
            });

            // Right-click on blank space
            if (ImGui::BeginPopupContextWindow(0, 1 | ImGuiPopupFlags_NoOpenOverItems))
            {
                if (ImGui::MenuItem("Create Empty Entity"))
                    m_Context->CreateEntity("Empty Entity");

                ImGui::EndPopup();
            }
        }

        ImGui::End();

        // Separate window for properties - ideally this should be in its own panel class
        // but for now we can keep it connected or just store selection here.
        ImGui::Begin("Properties");
        if (m_SelectionContext)
        {
            DrawComponents(m_SelectionContext);
        }
        ImGui::End();
    }

    void SceneHierarchyPanel::DrawEntityNode(Entity entity)
    {
        auto& tag = entity.GetComponent<TagComponent>().Tag;
        
        ImGuiTreeNodeFlags flags = ((m_SelectionContext == entity) ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow;
        flags |= ImGuiTreeNodeFlags_SpanAvailWidth;
        
        // If no children, make it a leaf node (no arrow)
        // Check children count
        bool hasChildren = false;
        if(entity.HasComponent<RelationshipComponent>())
        {
             hasChildren = !entity.GetComponent<RelationshipComponent>().Children.empty();
        }

        if(!hasChildren)
        {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }

        bool opened = ImGui::TreeNodeEx((void*)(uint64_t)(uint32_t)entity.GetID(), flags, tag.c_str());
        
        if (ImGui::IsItemClicked())
        {
            m_SelectionContext = entity;
        }

        bool entityDeleted = false;
        if (ImGui::BeginPopupContextItem())
        {
            if (ImGui::MenuItem("Delete Entity"))
                entityDeleted = true;

            ImGui::EndPopup();
        }

        if (opened)
        {
            // Recursively draw children
            if(entity.HasComponent<RelationshipComponent>())
            {
                for(auto childUUID : entity.GetComponent<RelationshipComponent>().Children)
                {
                    Entity child = m_Context->GetEntityByUUID(childUUID);
                    if(child)
                    {
                        DrawEntityNode(child);
                    }
                }
            }
            ImGui::TreePop();
        }

        if (entityDeleted)
        {
            m_Context->DestroyEntity(entity);
            if (m_SelectionContext == entity)
                m_SelectionContext = {};
        }
    }

    void SceneHierarchyPanel::DrawComponents(Entity entity)
    {
        if (entity.HasComponent<TagComponent>())
        {
            auto& tag = entity.GetComponent<TagComponent>().Tag;

            char buffer[256];
            memset(buffer, 0, sizeof(buffer));
            strncpy_s(buffer, tag.c_str(), sizeof(buffer));
            if (ImGui::InputText("Tag", buffer, sizeof(buffer)))
            {
                tag = std::string(buffer);
            }
        }
        
        if (entity.HasComponent<TransformComponent>())
        {
            if(ImGui::TreeNodeEx((void*)typeid(TransformComponent).hash_code(), ImGuiTreeNodeFlags_DefaultOpen, "Transform"))
            {
                auto& tc = entity.GetComponent<TransformComponent>();
                ImGui::DragFloat3("Position", glm::value_ptr(tc.Translation), 0.1f);
                
                glm::vec3 rotation = glm::degrees(tc.Rotation);
                if (ImGui::DragFloat3("Rotation", glm::value_ptr(rotation), 0.1f))
                    tc.Rotation = glm::radians(rotation);
                    
                ImGui::DragFloat3("Scale", glm::value_ptr(tc.Scale), 0.1f);
                
                ImGui::TreePop();
            }
        }
    }

}
