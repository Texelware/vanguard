#include "Vanguard/Core/SceneSerializer.h"
#include "Vanguard/Core/Entity.h"
#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/AssetRegistrySubsystem.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"

#include <nlohmann/json.hpp>
#include <fstream>
#include <iomanip>

using json = nlohmann::json;

namespace Vanguard::core
{
    // Helper to serialize glm vectors
    namespace 
    {
        void SerializeVec3(json& j, const glm::vec3& vec)
        {
            j = { vec.x, vec.y, vec.z };
        }
        
        glm::vec3 DeserializeVec3(const json& j)
        {
            return glm::vec3(j[0], j[1], j[2]);
        }
    }

    SceneSerializer::SceneSerializer(const Ref<Scene>& scene, SubsystemManager* subsystemManager)
        : m_Scene(scene), m_SubsystemManager(subsystemManager)
    {
    }

    void SceneSerializer::Serialize(const std::string& filepath)
    {
        json sceneJson;
        sceneJson["Scene"] = "Untitled";
        json entitiesArray = json::array();

        m_Scene->m_Registry.view<IDComponent>().each([&](auto entityID, auto& idComponent)
        {
            Entity entity = { entityID, m_Scene.get() };
            if (!entity)
                return;
            
            json entityJson;
            entityJson["Entity"] = (uint64_t)idComponent.ID;

            if (entity.HasComponent<TagComponent>())
            {
                entityJson["TagComponent"] = {
                    { "Tag", entity.GetComponent<TagComponent>().Tag }
                };
            }

            if (entity.HasComponent<TransformComponent>())
            {
                auto& tc = entity.GetComponent<TransformComponent>();
                json tcJson;
                SerializeVec3(tcJson["Translation"], tc.Translation);
                SerializeVec3(tcJson["Rotation"], tc.Rotation);
                SerializeVec3(tcJson["Scale"], tc.Scale);
                entityJson["TransformComponent"] = tcJson;
            }

            // RelationshipComponent
            if (entity.HasComponent<RelationshipComponent>())
            {
                auto& rc = entity.GetComponent<RelationshipComponent>();
                json rcJson;
                rcJson["Parent"] = (uint64_t)rc.Parent;
                // We serialize children too just in case we wan't to verify integrity, 
                // but reconstructing from 'Parent' links is safer to avoid circular logic or desync.
                // Actually, let's keep it simple: Parent is the source of truth.
                entityJson["RelationshipComponent"] = rcJson;
            }
            
            // StaticMeshComponent
            if (entity.HasComponent<StaticMeshComponent>())
            {
                auto& smc = entity.GetComponent<StaticMeshComponent>();
                json smcJson;
                
                auto* assetRegistry = m_SubsystemManager ? m_SubsystemManager->GetSubsystem<AssetRegistrySubsystem>() : nullptr;
                
                if (smc.MeshAsset && assetRegistry)
                {
                    std::string absolutePath = smc.MeshAsset->GetPath();
                    std::string virtualPath = assetRegistry->ToVirtualPath(absolutePath);
                    smcJson["MeshAssetPath"] = virtualPath;
                }
                else
                {
                    smcJson["MeshAssetPath"] = "";
                }
                
                // Material array serialization removed entirely until .vmat files are implemented.
                // Materials are currently generated in-memory by Assimp and have no disk path.

                entityJson["StaticMeshComponent"] = smcJson;
            }

            entitiesArray.push_back(entityJson);
        });

        sceneJson["Entities"] = entitiesArray;

        std::ofstream fout(filepath);
        if (fout.is_open())
        {
            fout << std::setw(4) << sceneJson << std::endl;
            fout.close();
            VG_CORE_INFO("Serialized scene to: {0}", filepath);
        }
        else
        {
            VG_CORE_ERROR("Failed to serialize scene to: {0}", filepath);
        }
    }

    bool SceneSerializer::Deserialize(const std::string& filepath)
    {
        std::ifstream fin(filepath);
        if (!fin.is_open())
        {
            VG_CORE_ERROR("Failed to open scene file: {0}", filepath);
            return false;
        }

        json sceneJson;
        try
        {
            fin >> sceneJson;
        }
        catch (const json::parse_error& e)
        {
            VG_CORE_ERROR("Failed to parse scene file: {0}", e.what());
            return false;
        }

        std::string sceneName = sceneJson.value("Scene", "Untitled");
        VG_CORE_INFO("Deserializing scene: {0}", sceneName);

        auto entities = sceneJson["Entities"];
        if (entities.is_array())
        {
            for (auto& entityJson : entities)
            {
                // Create entity
                std::string name;
                auto tagComponent = entityJson["TagComponent"];
                if (tagComponent.is_object())
                    name = tagComponent["Tag"];

                uint64_t uuid = entityJson["Entity"];

                Entity deserializedEntity = m_Scene->CreateEntityWithUUID(uuid, name);

                // Transform
                auto transformComponent = entityJson["TransformComponent"];
                if (transformComponent.is_object())
                {
                    // Entities have Transform by default via CreateEntity, so just get it
                    auto& tc = deserializedEntity.GetComponent<TransformComponent>();
                    tc.Translation = DeserializeVec3(transformComponent["Translation"]);
                    tc.Rotation = DeserializeVec3(transformComponent["Rotation"]);
                    tc.Scale = DeserializeVec3(transformComponent["Scale"]);
                }
                
                // Relationship
                auto relationshipComponent = entityJson["RelationshipComponent"];
                if (relationshipComponent.is_object())
                {
                    auto& rc = deserializedEntity.GetComponent<RelationshipComponent>();
                    rc.Parent = (uint64_t)relationshipComponent["Parent"]; // Only set parent; children are rebuilt in 2nd pass
                }
                
                // StaticMeshComponent
                auto smcComponent = entityJson["StaticMeshComponent"];
                if (smcComponent.is_object())
                {
                    auto& smc = deserializedEntity.AddComponent<StaticMeshComponent>();
                    
                    std::string meshVirtualPath = smcComponent.value("MeshAssetPath", "");
                    
                    auto* assetRegistry = m_SubsystemManager ? m_SubsystemManager->GetSubsystem<AssetRegistrySubsystem>() : nullptr;
                    auto* assetManager = m_SubsystemManager ? m_SubsystemManager->GetSubsystem<AssetManagerSubsystem>() : nullptr;
                    
                    if (!meshVirtualPath.empty() && assetRegistry && assetManager)
                    {
                        std::string absolutePath = assetRegistry->ToAbsolutePath(meshVirtualPath).string();
                        smc.MeshAsset = assetManager->LoadAsset<StaticMesh>(absolutePath);
                    }
                    
                    // Material deserialization removed temporarily. 
                    // When the StaticMesh loads above, it automatically repopulates the 
                    // MaterialOverrides array with default in-memory materials from Assimp!
                }
            }
        }

        // Second pass: Link children
        m_Scene->m_Registry.view<IDComponent, RelationshipComponent>().each([&](auto entity, auto& idComp, auto& relComp)
        {
            if (relComp.Parent != 0)
            {
                // Find parent and add this to its children list
                Entity parentEntity = m_Scene->GetEntityByUUID(relComp.Parent);
                if (parentEntity)
                {
                    // Directly access children vector to avoid recursive "ParentEntity" logic during load
                    parentEntity.GetComponent<RelationshipComponent>().Children.push_back(idComp.ID);
                }
            }
        });

        return true;
    }
}
