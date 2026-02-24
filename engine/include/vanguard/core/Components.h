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
}
