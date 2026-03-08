#pragma once

#include "Vanguard/Core/UUID.h"
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>
#include <vector>

#include "Vanguard/Core/Assets/StaticMesh.h"
#include "Vanguard/Core/Assets/Material.h"

namespace Vanguard::core
{
    struct IDComponent
    {
        UUID ID;

        IDComponent() = default;
        IDComponent(const IDComponent&) = default;
        IDComponent(const UUID& uuid)
            : ID(uuid) {}
    };

    struct RelationshipComponent
    {
        UUID Parent = 0; // 0 (invalid UUID) means root (no parent)
        std::vector<UUID> Children;

        RelationshipComponent() = default;
        RelationshipComponent(const RelationshipComponent&) = default;
    };

    struct TagComponent
    {
        std::string Tag;

        TagComponent() = default;
        TagComponent(const TagComponent&) = default;
        TagComponent(const std::string& tag)
            : Tag(tag) {}
    };

    struct TransformComponent
    {
        glm::vec3 Translation;
        glm::vec3 Rotation;
        glm::vec3 Scale;

        TransformComponent() 
            : Translation(0.0f, 0.0f, 0.0f)
            , Rotation(0.0f, 0.0f, 0.0f)
            , Scale(1.0f, 1.0f, 1.0f) 
        {}

        TransformComponent(const TransformComponent&) = default;

        TransformComponent(const glm::vec3& translation)
            : Translation(translation), Rotation(0.0f), Scale(1.0f) {}

        glm::mat4 GetTransform() const
        {
            glm::mat4 rotation = glm::toMat4(glm::quat(Rotation));

            return glm::translate(glm::mat4(1.0f), Translation)
                * rotation
                * glm::scale(glm::mat4(1.0f), Scale);
        }
    };

    struct StaticMeshComponent
    {
        Ref<StaticMesh> MeshAsset;
        std::vector<Ref<Material>> MaterialOverrides;

        StaticMeshComponent() = default;
        StaticMeshComponent(const StaticMeshComponent&) = default;
        StaticMeshComponent(Ref<StaticMesh> mesh)
            : MeshAsset(mesh) {}
    };

    // ─── Light Components ─────────────────────────────────────
    // Direction for Directional and Spot lights is derived from
    // the owning entity's TransformComponent rotation (forward = -Z).

    struct DirectionalLightComponent
    {
        glm::vec3 Color     = glm::vec3(1.0f, 0.95f, 0.9f);
        float     Intensity = 1.0f;
        bool      CastShadows   = true;
        float     ShadowDistance = 50.0f;   // How far from the camera shadows extend (world units)
        float     ShadowBias    = 0.002f;   // Depth bias for shadow acne prevention

        DirectionalLightComponent() = default;
        DirectionalLightComponent(const DirectionalLightComponent&) = default;
    };

    struct PointLightComponent
    {
        glm::vec3 Color     = glm::vec3(1.0f, 1.0f, 1.0f);
        float     Intensity = 1.0f;
        float     Radius    = 10.0f;   // Attenuation range

        PointLightComponent() = default;
        PointLightComponent(const PointLightComponent&) = default;
    };

    struct SpotLightComponent
    {
        glm::vec3 Color      = glm::vec3(1.0f, 1.0f, 1.0f);
        float     Intensity  = 1.0f;
        float     Radius     = 15.0f;  // Attenuation range
        float     InnerAngle = 20.0f;  // Degrees — full brightness cone
        float     OuterAngle = 35.0f;  // Degrees — falloff cone
        bool      CastShadows = false;
        float     ShadowBias  = 0.002f;

        SpotLightComponent() = default;
        SpotLightComponent(const SpotLightComponent&) = default;
    };

    struct SkylightComponent
    {
        std::string HDRIPath;           // Path to .hdr environment map
        float       Intensity = 1.0f;
        glm::vec3   Tint      = glm::vec3(1.0f);

        SkylightComponent() = default;
        SkylightComponent(const SkylightComponent&) = default;
    };
}
