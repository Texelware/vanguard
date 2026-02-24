#pragma once

#include "Vanguard/Core/AssetLoader.h"
#include "Vanguard/Core/Assets/StaticMesh.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <nvrhi/nvrhi.h>

namespace Vanguard::core
{
    class Texture; // Forward declaration

    class StaticMeshLoader : public AssetLoader
    {
    public:
        StaticMeshLoader(nvrhi::IDevice* device); 
        virtual ~StaticMeshLoader() = default;

        virtual bool CanLoad(const std::string& extension) const override;
        virtual Ref<Asset> Load(const std::string& path) override;

    private:
        void ProcessNode(aiNode* node, const aiScene* scene, std::vector<Vertex>& outVertices, std::vector<uint32_t>& outIndices, std::vector<SubMesh>& outSubmeshes);
        void ProcessMesh(aiMesh* mesh, const aiScene* scene, std::vector<Vertex>& outVertices, std::vector<uint32_t>& outIndices, std::vector<SubMesh>& outSubmeshes);
        void ProcessMaterials(const aiScene* scene, std::shared_ptr<StaticMesh> staticMesh, const std::string& modelDirectory);

        // Texture loading helpers
        std::shared_ptr<Texture> LoadTextureFromFile(const std::string& path);
        std::shared_ptr<Texture> LoadEmbeddedTexture(const aiTexture* aiTex);
        std::shared_ptr<Texture> UploadTextureToGPU(const uint8_t* data, int width, int height, const std::string& debugName);

        nvrhi::IDevice* m_Device;
        nvrhi::CommandListHandle m_UploadCommandList;
    };
}
