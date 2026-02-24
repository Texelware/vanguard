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
        m_RenamingEntity = {};
        memset(m_RenameBuffer, 0, sizeof(m_RenameBuffer));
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

            // Allow dropping onto empty space to unparent entities
            float avail = ImGui::GetContentRegionAvail().y;
            if (avail > 0.0f)
            {
                ImGui::Dummy(ImVec2(ImGui::GetContentRegionAvail().x, avail));
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENE_HIERARCHY_ENTITY"))
                    {
                        uint32_t droppedEntityID = *(const uint32_t*)payload->Data;
                        Entity droppedEntity{ (entt::entity)droppedEntityID, m_Context.get() };
                        m_Context->UnparentEntity(droppedEntity);
                    }
                    ImGui::EndDragDropTarget();
                }
            }

            // Right-click on blank space
            if (ImGui::BeginPopupContextWindow(0, 1 | ImGuiPopupFlags_NoOpenOverItems))
            {
                if (ImGui::MenuItem("Create Empty Entity"))
                    m_Context->CreateEntity("Empty Entity");

                ImGui::EndPopup();
            }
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

        std::string nodeName = (m_RenamingEntity == entity) ? " " : tag;
        bool opened = ImGui::TreeNodeEx((void*)(uint64_t)(uint32_t)entity.GetID(), flags, "%s", nodeName.c_str());
        
        // Drag Source
        if (ImGui::BeginDragDropSource())
        {
            uint32_t entityID = entity.GetID();
            ImGui::SetDragDropPayload("SCENE_HIERARCHY_ENTITY", &entityID, sizeof(uint32_t));
            ImGui::Text("%s", tag.c_str());
            ImGui::EndDragDropSource();
        }

        // Drag Target
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SCENE_HIERARCHY_ENTITY"))
            {
                uint32_t droppedEntityID = *(const uint32_t*)payload->Data;
                Entity droppedEntity{ (entt::entity)droppedEntityID, m_Context.get() };
                
                // Parent the dropped entity to this entity (don't parent to self)
                if (droppedEntity != entity)
                {
                    m_Context->ParentEntity(droppedEntity, entity);
                }
            }
            ImGui::EndDragDropTarget();
        }
        
        if (ImGui::IsItemClicked())
        {
            m_SelectionContext = entity;
        }

        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
        {
            m_RenamingEntity = entity;
            memset(m_RenameBuffer, 0, sizeof(m_RenameBuffer));
            strncpy_s(m_RenameBuffer, tag.c_str(), sizeof(m_RenameBuffer));
        }

        if (m_RenamingEntity == entity)
        {
            ImGui::SameLine();
            ImGui::PushItemWidth(-1);
            if (ImGui::InputText("##Rename", m_RenameBuffer, sizeof(m_RenameBuffer), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll))
            {
                tag = std::string(m_RenameBuffer);
                m_RenamingEntity = {};
            }
            ImGui::PopItemWidth();
            
            // Auto focus on open
            if (ImGui::IsItemActive() == false && ImGui::IsItemDeactivated() == false)
            {
                ImGui::SetKeyboardFocusHere(-1);
            }
            
            if (ImGui::IsItemDeactivated())
            {
                tag = std::string(m_RenameBuffer);
                m_RenamingEntity = {};
            }
        }

        bool entityDeleted = false;
        if (ImGui::BeginPopupContextItem())
        {
            if (ImGui::MenuItem("Create Child Entity"))
            {
                Entity child = m_Context->CreateEntity("Empty Entity");
                m_Context->ParentEntity(child, entity);
            }
            if (ImGui::MenuItem("Rename"))
            {
                m_RenamingEntity = entity;
                memset(m_RenameBuffer, 0, sizeof(m_RenameBuffer));
                strncpy_s(m_RenameBuffer, tag.c_str(), sizeof(m_RenameBuffer));
            }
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
}
