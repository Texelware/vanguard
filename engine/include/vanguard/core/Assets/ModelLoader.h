#pragma once

#include "Vanguard/Core/AssetLoader.h"
#include "Vanguard/Core/Assets/Model.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <nvrhi/nvrhi.h>

namespace Vanguard::core
{
    class ModelLoader : public AssetLoader
    {
    public:
        ModelLoader(nvrhi::IDevice* device); 
        virtual ~ModelLoader() = default;

        virtual bool CanLoad(const std::string& extension) const override;
        virtual Ref<Asset> Load(const std::string& path) override;

    private:
        void ProcessNode(aiNode* node, const aiScene* scene, std::shared_ptr<Model> model);
        std::shared_ptr<Mesh> ProcessMesh(aiMesh* mesh, const aiScene* scene);
        void ProcessMaterials(const aiScene* scene, std::shared_ptr<Model> model);

        nvrhi::IDevice* m_Device;
    };
}
