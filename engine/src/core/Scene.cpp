#include "Vanguard/Core/Scene.h"
#include "Vanguard/Core/Entity.h"
#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Systems/RenderSystem.h"

namespace Vanguard::core
{
    Scene::Scene()
    {
    }

    Scene::~Scene()
    {
    }

    Entity Scene::CreateEntity(const std::string& name)
    {
        return CreateEntityWithUUID(UUID(), name);
    }

    Entity Scene::CreateEntityWithUUID(UUID uuid, const std::string& name)
    {
        Entity entity = { m_Registry.create(), this };
        entity.AddComponent<IDComponent>(uuid);
        entity.AddComponent<TransformComponent>();
        entity.AddComponent<RelationshipComponent>();
        auto& tag = entity.AddComponent<TagComponent>();
        tag.Tag = name.empty() ? "Entity" : name;

        m_EntityMap[uuid] = entity;

        return entity;
    }

    void Scene::DestroyEntity(Entity entity)
    {
        m_EntityMap.erase(entity.GetUUID());
        m_Registry.destroy(entity);
    }

    Entity Scene::GetEntityByUUID(UUID uuid)
    {
        // TODO: Assert if key doesn't exist?
        if (m_EntityMap.find(uuid) != m_EntityMap.end())
            return { m_EntityMap.at(uuid), this };

        return {};
    }

    Entity Scene::TryGetEntityByUUID(UUID uuid)
    {
        if (m_EntityMap.find(uuid) != m_EntityMap.end())
            return { m_EntityMap.at(uuid), this };
        return {};
    }

    void Scene::ParentEntity(Entity entity, Entity parent)
    {
        if (entity.GetParentUUID() == parent.GetUUID()) return;

        UnparentEntity(entity);

        entity.GetComponent<RelationshipComponent>().Parent = parent.GetUUID();
        parent.GetComponent<RelationshipComponent>().Children.push_back(entity.GetUUID());
    }

    void Scene::UnparentEntity(Entity entity)
    {
        auto& relation = entity.GetComponent<RelationshipComponent>();
        if (relation.Parent == 0) return;

        Entity parent = GetEntityByUUID(relation.Parent);
        if (parent)
        {
            auto& children = parent.GetComponent<RelationshipComponent>().Children;
            auto it = std::find(children.begin(), children.end(), entity.GetUUID());
            if (it != children.end())
                children.erase(it);
        }

        relation.Parent = 0;
    }

    std::vector<Entity> Scene::GetChildren(Entity entity)
    {
        std::vector<Entity> children;
        auto& relation = entity.GetComponent<RelationshipComponent>();
        for (auto& childID : relation.Children)
        {
            Entity child = GetEntityByUUID(childID);
            if (child)
                children.push_back(child);
        }
        return children;
    }

    void Scene::OnUpdate(float ts, RenderingSubsystem* renderer)
    {
        // --- TODO: PHYSICS SYSTEM (Pre-Render) ---
        // --- TODO: SCRIPTING SYSTEM ---
        
        // --- RENDER SYSTEM (Submit Phase) ---
        if (renderer)
        {
            RenderSystem::SubmitScene(m_Registry, renderer);
        }
    }
}
