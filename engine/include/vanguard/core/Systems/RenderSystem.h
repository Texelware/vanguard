#pragma once

#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Components.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/RenderPipeline.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

namespace Vanguard::core::RenderSystem
{
    /**
     * @brief Helper: compute the forward direction (-Z) from Euler rotation angles.
     */
    inline glm::vec3 ForwardFromRotation(const glm::vec3& eulerRadians)
    {
        glm::quat q(eulerRadians);
        return glm::normalize(q * glm::vec3(0.0f, 0.0f, -1.0f));
    }

    /**
     * @brief Collects all light entities in the registry and uploads them to the RenderingSubsystem.
     */
    inline void SubmitLights(entt::registry& registry, RenderingSubsystem* renderer)
    {
        if (!renderer) return;

        std::vector<LightData> lights;

        // ─── Directional Lights ───
        {
            auto view = registry.view<TransformComponent, DirectionalLightComponent>();
            for (auto entity : view)
            {
                auto [tc, lc] = view.get<TransformComponent, DirectionalLightComponent>(entity);

                glm::vec3 lightDir = ForwardFromRotation(tc.Rotation);

                LightData ld{};
                ld.ColorIntensity  = glm::vec4(lc.Color, lc.Intensity);
                ld.Position        = glm::vec4(0.0f); // not used for directional
                ld.Direction       = glm::vec4(lightDir, 0.0f);
                ld.Params          = glm::vec4(0.0f, 0.0f, 0.0f, 0.0f); // type 0 = directional
                ld.CastShadows     = lc.CastShadows;
                ld.ShadowDistance   = lc.ShadowDistance;
                ld.ShadowBias      = lc.ShadowBias;
                // NOTE: LightViewProj is computed in StandardPipeline::Render()
                //       where the camera position is available for frustum centering.

                lights.push_back(ld);
            }
        }

        // ─── Point Lights ───
        {
            auto view = registry.view<TransformComponent, PointLightComponent>();
            for (auto entity : view)
            {
                auto [tc, lc] = view.get<TransformComponent, PointLightComponent>(entity);

                LightData ld{};
                ld.ColorIntensity = glm::vec4(lc.Color, lc.Intensity);
                ld.Position       = glm::vec4(tc.Translation, 1.0f);
                ld.Direction      = glm::vec4(0.0f); // not used for point
                ld.Params         = glm::vec4(lc.Radius, 0.0f, 0.0f, 1.0f); // type 1 = point
                lights.push_back(ld);
            }
        }

        // ─── Spot Lights ───
        {
            auto view = registry.view<TransformComponent, SpotLightComponent>();
            for (auto entity : view)
            {
                auto [tc, lc] = view.get<TransformComponent, SpotLightComponent>(entity);

                LightData ld{};
                ld.ColorIntensity = glm::vec4(lc.Color, lc.Intensity);
                ld.Position       = glm::vec4(tc.Translation, 1.0f);
                ld.Direction      = glm::vec4(ForwardFromRotation(tc.Rotation), 0.0f);
                ld.Params         = glm::vec4(
                    lc.Radius,
                    glm::cos(glm::radians(lc.InnerAngle)),
                    glm::cos(glm::radians(lc.OuterAngle)),
                    2.0f  // type 2 = spot
                );
                ld.CastShadows   = lc.CastShadows;
                ld.ShadowBias    = lc.ShadowBias;
                // NOTE: LightViewProj computed in StandardPipeline::Render()
                lights.push_back(ld);
            }
        }

        renderer->SetSceneLights(lights);

        // ─── Skylight (first one wins — only one skylight supported) ───
        {
            auto view = registry.view<SkylightComponent>();
            bool found = false;
            for (auto entity : view)
            {
                if (found) break;
                auto& skyComp = view.get<SkylightComponent>(entity);
                
                SkylightData skyData;
                skyData.HDRIPath  = skyComp.HDRIPath;
                skyData.Intensity = skyComp.Intensity;
                skyData.Tint      = skyComp.Tint;
                skyData.IsValid   = !skyComp.HDRIPath.empty();
                
                renderer->SetSkylightData(skyData);
                found = true;
            }

            if (!found)
            {
                // No skylight — send empty data
                SkylightData emptyData;
                renderer->SetSkylightData(emptyData);
            }
        }
    }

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

        // Upload lights BEFORE meshes so the pipeline has them when Render() fires
        SubmitLights(registry, renderer);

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

