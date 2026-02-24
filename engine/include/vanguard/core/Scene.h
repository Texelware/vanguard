#pragma once

#include "Vanguard/Core/UUID.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>

namespace Vanguard::core
{
    class Entity;
    class RenderingSubsystem;

    class Scene
    {
    public:
        Scene();
        virtual ~Scene();

        Entity CreateEntity(const std::string& name = std::string());
        Entity CreateEntityWithUUID(UUID uuid, const std::string& name = std::string());
        void DestroyEntity(Entity entity);

        Entity GetEntityByUUID(UUID uuid);
        Entity TryGetEntityByUUID(UUID uuid);

        void ParentEntity(Entity entity, Entity parent);
        void UnparentEntity(Entity entity);
        std::vector<Entity> GetChildren(Entity entity);

        void OnUpdate(float ts, RenderingSubsystem* renderer = nullptr);

        template<typename... Components>
        auto GetAllEntitiesWith()
        {
            return m_Registry.view<Components...>();
        }

    private:
        entt::registry m_Registry;
        std::unordered_map<UUID, entt::entity> m_EntityMap;
        
        friend class Entity;
        friend class SceneSerializer;
    };
}
