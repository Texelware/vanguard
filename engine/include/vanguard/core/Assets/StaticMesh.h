#pragma once

#include "Vanguard/Core/Asset.h"
#include <vector>
#include <memory>
#include <nvrhi/nvrhi.h>
#include <glm/glm.hpp>

namespace Vanguard::core
{
    struct Vertex
    {
        glm::vec3 Position;
        glm::vec3 Normal;
        glm::vec2 TexCoords;
    };

    struct SubMesh
    {
        uint32_t BaseVertex = 0;
        uint32_t BaseIndex = 0;
        uint32_t MaterialIndex = 0;
        uint32_t IndexCount = 0;
        uint32_t VertexCount = 0;
    };
    
    class Material;

    class StaticMesh : public Asset
    {
    public:
        StaticMesh(nvrhi::IDevice* device, const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, const std::vector<SubMesh>& submeshes);
        virtual ~StaticMesh();

        nvrhi::BufferHandle GetVertexBuffer() const { return m_VertexBuffer; }
        nvrhi::BufferHandle GetIndexBuffer() const { return m_IndexBuffer; }
        
        const std::vector<SubMesh>& GetSubMeshes() const { return m_SubMeshes; }
        
        void AddMaterial(std::shared_ptr<Material> material);
        const std::vector<std::shared_ptr<Material>>& GetMaterials() const { return m_Materials; }

    private:
        nvrhi::BufferHandle m_VertexBuffer;
        nvrhi::BufferHandle m_IndexBuffer;

        std::vector<SubMesh> m_SubMeshes;
        std::vector<std::shared_ptr<Material>> m_Materials;
    };
}
