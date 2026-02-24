#include "Vanguard/Core/Assets/StaticMesh.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Assets/Material.h"

namespace Vanguard::core
{
    StaticMesh::StaticMesh(nvrhi::IDevice* device, const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices, const std::vector<SubMesh>& submeshes)
        : m_SubMeshes(submeshes)
    {
        m_Type = EAssetType::StaticMesh;

        if (vertices.empty() || indices.empty())
        {
            VG_CORE_WARN("StaticMesh: Creating empty mesh!");
            return;
        }

        nvrhi::BufferDesc vbDesc;
        vbDesc.isVertexBuffer = true;
        vbDesc.byteSize = vertices.size() * sizeof(Vertex);
        vbDesc.debugName = "StaticMesh VertexBuffer";
        vbDesc.initialState = nvrhi::ResourceStates::VertexBuffer;
        vbDesc.keepInitialState = true;

        m_VertexBuffer = device->createBuffer(vbDesc);

        nvrhi::BufferDesc ibDesc;
        ibDesc.isIndexBuffer = true;
        ibDesc.byteSize = indices.size() * sizeof(uint32_t);
        ibDesc.debugName = "StaticMesh IndexBuffer";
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
        else
        {
            VG_CORE_ERROR("StaticMesh: Failed to create buffers!");
        }
    }

    StaticMesh::~StaticMesh()
    {
    }

    void StaticMesh::AddMaterial(std::shared_ptr<Material> material)
    {
        m_Materials.push_back(material);
    }
}
