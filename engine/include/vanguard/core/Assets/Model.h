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

    class Mesh
    {
    public:
        Mesh(nvrhi::IDevice* device, const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices);
        ~Mesh();

        nvrhi::BufferHandle GetVertexBuffer() const { return m_VertexBuffer; }
        nvrhi::BufferHandle GetIndexBuffer() const { return m_IndexBuffer; }
        uint32_t GetIndexCount() const { return m_IndexCount; }

        void SetMaterialIndex(uint32_t index) { m_MaterialIndex = index; }
        uint32_t GetMaterialIndex() const { return m_MaterialIndex; }

    private:
        nvrhi::BufferHandle m_VertexBuffer;
        nvrhi::BufferHandle m_IndexBuffer;
        uint32_t m_IndexCount = 0;
        uint32_t m_MaterialIndex = 0;
    };

    class Material; 

    class Model : public Asset
    {
    public:
        Model();
        ~Model();

        void AddMesh(std::shared_ptr<Mesh> mesh);
        const std::vector<std::shared_ptr<Mesh>>& GetMeshes() const { return m_Meshes; }
        
        void AddMaterial(std::shared_ptr<Material> material);
        const std::vector<std::shared_ptr<Material>>& GetMaterials() const { return m_Materials; }

    private:
        std::vector<std::shared_ptr<Mesh>> m_Meshes;
        std::vector<std::shared_ptr<Material>> m_Materials;
    };
}
