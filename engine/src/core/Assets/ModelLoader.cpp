#include "Vanguard/Core/Assets/ModelLoader.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{
    ModelLoader::ModelLoader(nvrhi::IDevice* device)
        : m_Device(device)
    {
    }

    bool ModelLoader::CanLoad(const std::string& extension) const
    {
        return extension == ".obj" || extension == ".fbx" || extension == ".gltf" || extension == ".glb";
    }

    Ref<Asset> ModelLoader::Load(const std::string& path)
    {
        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(path, 
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            VG_CORE_ERROR("Assimp Error: {}", importer.GetErrorString());
            return nullptr;
        }

        auto model = std::make_shared<Model>();

        ProcessNode(scene->mRootNode, scene, model);

        return model;
    }

    void ModelLoader::ProcessNode(aiNode* node, const aiScene* scene, std::shared_ptr<Model> model)
    {
        // Process meshes in this node
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            auto processedMesh = ProcessMesh(mesh, scene);
            if (processedMesh)
            {
                model->AddMesh(processedMesh);
            }
        }

        // Process children
        for (unsigned int i = 0; i < node->mNumChildren; i++)
        {
            ProcessNode(node->mChildren[i], scene, model);
        }
    }

    std::shared_ptr<Mesh> ModelLoader::ProcessMesh(aiMesh* mesh, const aiScene* scene)
    {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            
            // Position
            vertex.Position.x = mesh->mVertices[i].x;
            vertex.Position.y = mesh->mVertices[i].y;
            vertex.Position.z = mesh->mVertices[i].z;

            // Normal
            if (mesh->HasNormals())
            {
                vertex.Normal.x = mesh->mNormals[i].x;
                vertex.Normal.y = mesh->mNormals[i].y;
                vertex.Normal.z = mesh->mNormals[i].z;
            }
            else
            {
                vertex.Normal = glm::vec3(0.0f);
            }

            // Texture Coordinates
            if (mesh->mTextureCoords[0])
            {
                vertex.TexCoords.x = mesh->mTextureCoords[0][i].x;
                vertex.TexCoords.y = mesh->mTextureCoords[0][i].y;
            }
            else
            {
                vertex.TexCoords = glm::vec2(0.0f);
            }

            vertices.push_back(vertex);
        }

        // Indices
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
            {
                indices.push_back(face.mIndices[j]);
            }
        }

        return std::make_shared<Mesh>(m_Device, vertices, indices);
    }
}
