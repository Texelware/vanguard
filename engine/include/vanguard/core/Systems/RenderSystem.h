#pragma once

#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include <entt/entt.hpp>

namespace Vanguard::core::RenderSystem
{
    /**
     * @brief Submits all renderable entities in the scene to the RenderingSubsystem queue.
     * 
     * This is a completely stateless Data-Oriented System function.
     * It extracts transform and rendering data from the ECS registry
     * and passes it down to the GPU pipeline API layer.
     */
    inline void SubmitScene(entt::registry& registry, RenderingSubsystem* renderer)
    {
        if (!renderer) return;

        auto view = registry.view<TransformComponent, StaticMeshComponent>();

        for (auto entity : view)
        {
            auto [transform, smc] = view.get<TransformComponent, StaticMeshComponent>(entity);

            if (smc.MeshAsset)
            {
                DrawCommand cmd;
                cmd.Mesh = smc.MeshAsset;
                cmd.Materials = smc.MaterialOverrides;
                cmd.Transform = transform.GetTransform();
                cmd.EntityID = static_cast<int>(entity);
                
                renderer->SubmitMesh(cmd);
            }
        }
    }
}
