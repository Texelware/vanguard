#include "Vanguard/Core/Assets/Model.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Assets/Material.h"

namespace Vanguard::core
{
    Mesh::Mesh(nvrhi::IDevice* device, const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices)
        : m_IndexCount((uint32_t)indices.size())
    {
        nvrhi::BufferDesc vbDesc;
        vbDesc.isVertexBuffer = true;
        vbDesc.byteSize = vertices.size() * sizeof(Vertex);
        vbDesc.debugName = "VertexBuffer";
        vbDesc.initialState = nvrhi::ResourceStates::VertexBuffer;
        vbDesc.keepInitialState = true;

        m_VertexBuffer = device->createBuffer(vbDesc);

        nvrhi::BufferDesc ibDesc;
        ibDesc.isIndexBuffer = true;
        ibDesc.byteSize = indices.size() * sizeof(uint32_t);
        ibDesc.debugName = "IndexBuffer";
        ibDesc.initialState = nvrhi::ResourceStates::IndexBuffer;
        ibDesc.keepInitialState = true;

        m_IndexBuffer = device->createBuffer(ibDesc);

        if (m_VertexBuffer && m_IndexBuffer)
        {
            nvrhi::CommandListHandle commandList = device->createCommandList();
            commandList->open();
            commandList->writeBuffer(m_VertexBuffer, vertices.data(), vertices.size() * sizeof(Vertex));
            commandList->writeBuffer(m_IndexBuffer, indices.data(), indices.size() * sizeof(uint32_t));
            commandList->close();
            device->executeCommandList(commandList);
        }
    }

    Mesh::~Mesh()
    {
    }

    Model::Model()
    {
        m_Type = EAssetType::Mesh;
    }

    Model::~Model()
    {
    }
    
    void Model::AddMesh(std::shared_ptr<Mesh> mesh)
    {
        m_Meshes.push_back(mesh);
    }

    void Model::AddMaterial(std::shared_ptr<Material> material)
    {
        m_Materials.push_back(material);
    }
}
