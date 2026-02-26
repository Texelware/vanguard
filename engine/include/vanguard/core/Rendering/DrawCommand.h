#pragma once

#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Assets/StaticMesh.h"
#include "Vanguard/Core/Assets/Material.h"
#include <glm/glm.hpp>
#include <vector>

namespace Vanguard::core
{
    /**
     * @brief A stateless render packet containing everything needed to draw a single mesh.
     */
    struct DrawCommand 
    {
        Ref<StaticMesh> Mesh;
        std::vector<Ref<Material>> Materials;
        glm::mat4 Transform;
        int EntityID = -1;  // entt::entity integer ID for editor picking (-1 = none)
    };
}
