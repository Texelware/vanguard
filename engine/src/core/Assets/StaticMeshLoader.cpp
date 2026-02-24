#include "Vanguard/Core/Assets/StaticMeshLoader.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Assets/Material.h"
#include "Vanguard/Core/Assets/Texture.h"

#include <assimp/config.h>
#include <stb_image.h>
#include <filesystem>

namespace Vanguard::core
{
    StaticMeshLoader::StaticMeshLoader(nvrhi::IDevice* device)
        : m_Device(device)
    {
        // Dedicated command list for uploading texture data to the GPU
        m_UploadCommandList = m_Device->createCommandList();
    }

    bool StaticMeshLoader::CanLoad(const std::string& extension) const
    {
        return extension == ".obj" || extension == ".fbx" || extension == ".gltf" || extension == ".glb";
    }

    Ref<Asset> StaticMeshLoader::Load(const std::string& path)
    {
        Assimp::Importer importer;

        // Explicitly tell the FBX importer to read embedded textures
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_TEXTURES, true);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_MATERIALS, true);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_EMBEDDED_TEXTURES_LEGACY_NAMING, true);

        const aiScene* scene = importer.ReadFile(path, 
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenSmoothNormals | aiProcess_CalcTangentSpace);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            VG_CORE_ERROR("Assimp Error: {}", importer.GetErrorString());
            return nullptr;
        }

        // Collect all vertices, indices and submesh descriptors into unified arrays
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        std::vector<SubMesh> submeshes;

        ProcessNode(scene->mRootNode, scene, vertices, indices, submeshes);

        if (vertices.empty() || indices.empty())
        {
            VG_CORE_ERROR("StaticMeshLoader: No geometry found in '{}'", path);
            return nullptr;
        }

        VG_CORE_INFO("StaticMeshLoader: Loaded '{}' — {} vertices, {} indices, {} submeshes",
            path, vertices.size(), indices.size(), submeshes.size());

        // Create the StaticMesh with unified buffers
        auto staticMesh = std::make_shared<StaticMesh>(m_Device, vertices, indices, submeshes);

        // Process and attach materials (including textures)
        std::filesystem::path modelDir = std::filesystem::path(path).parent_path();
        ProcessMaterials(scene, staticMesh, modelDir.string());

        return staticMesh;
    }

    void StaticMeshLoader::ProcessNode(aiNode* node, const aiScene* scene,
        std::vector<Vertex>& outVertices, std::vector<uint32_t>& outIndices, std::vector<SubMesh>& outSubmeshes)
    {
        // Process meshes in this node
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            ProcessMesh(mesh, scene, outVertices, outIndices, outSubmeshes);
        }

        // Process children
        for (unsigned int i = 0; i < node->mNumChildren; i++)
        {
            ProcessNode(node->mChildren[i], scene, outVertices, outIndices, outSubmeshes);
        }
    }

    void StaticMeshLoader::ProcessMesh(aiMesh* mesh, const aiScene* scene,
        std::vector<Vertex>& outVertices, std::vector<uint32_t>& outIndices, std::vector<SubMesh>& outSubmeshes)
    {
        // Record the base offsets for this submesh within the unified arrays
        uint32_t baseVertex = static_cast<uint32_t>(outVertices.size());
        uint32_t baseIndex  = static_cast<uint32_t>(outIndices.size());

        // --- Vertices ---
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

            outVertices.push_back(vertex);
        }

        // --- Indices ---
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
            {
                outIndices.push_back(face.mIndices[j]);
            }
        }

        // --- SubMesh descriptor ---
        SubMesh subMesh;
        subMesh.BaseVertex    = baseVertex;
        subMesh.BaseIndex     = baseIndex;
        subMesh.IndexCount    = static_cast<uint32_t>(outIndices.size()) - baseIndex;
        subMesh.VertexCount   = static_cast<uint32_t>(outVertices.size()) - baseVertex;
        subMesh.MaterialIndex = mesh->mMaterialIndex;

        outSubmeshes.push_back(subMesh);
    }

    void StaticMeshLoader::ProcessMaterials(const aiScene* scene, std::shared_ptr<StaticMesh> staticMesh, const std::string& modelDirectory)
    {
        VG_CORE_INFO("StaticMeshLoader: Processing {} materials, scene has {} embedded textures",
            scene->mNumMaterials, scene->mNumTextures);

        // Log all embedded textures in the scene
        for (unsigned int t = 0; t < scene->mNumTextures; t++)
        {
            const aiTexture* tex = scene->mTextures[t];
            VG_CORE_INFO("  Embedded texture [{}]: {}x{}, format hint='{}', filename='{}'",
                t, tex->mWidth, tex->mHeight,
                tex->achFormatHint,
                tex->mFilename.C_Str());
        }

        for (unsigned int i = 0; i < scene->mNumMaterials; i++)
        {
            aiMaterial* material = scene->mMaterials[i];
            auto vMaterial = std::make_shared<Material>(material->GetName().C_Str());

            VG_CORE_INFO("  Material [{}]: '{}'", i, material->GetName().C_Str());

            // --- Read Colors ---
            aiColor3D color(0.0f, 0.0f, 0.0f);
            float value = 0.0f;

            if (material->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
            {
                vMaterial->SetVector3("AlbedoColor", { color.r, color.g, color.b });
            }

            if (material->Get(AI_MATKEY_ROUGHNESS_FACTOR, value) == AI_SUCCESS)
                vMaterial->SetFloat("Roughness", value);

            if (material->Get(AI_MATKEY_METALLIC_FACTOR, value) == AI_SUCCESS)
                vMaterial->SetFloat("Metallic", value);

            if (material->Get(AI_MATKEY_SHININESS, value) == AI_SUCCESS)
            {
                if (!vMaterial->HasFloat("Roughness"))
                {
                    float roughness = 1.0f - (glm::sqrt(value) / 10.0f);
                    vMaterial->SetFloat("Roughness", glm::clamp(roughness, 0.0f, 1.0f));
                }
            }

            // --- Log all texture types present on this material ---
            struct TexTypeInfo { aiTextureType type; const char* name; };
            static const TexTypeInfo allTypes[] = {
                { aiTextureType_DIFFUSE,        "DIFFUSE" },
                { aiTextureType_SPECULAR,       "SPECULAR" },
                { aiTextureType_AMBIENT,        "AMBIENT" },
                { aiTextureType_EMISSIVE,       "EMISSIVE" },
                { aiTextureType_HEIGHT,         "HEIGHT" },
                { aiTextureType_NORMALS,        "NORMALS" },
                { aiTextureType_SHININESS,      "SHININESS" },
                { aiTextureType_OPACITY,        "OPACITY" },
                { aiTextureType_DISPLACEMENT,   "DISPLACEMENT" },
                { aiTextureType_LIGHTMAP,       "LIGHTMAP" },
                { aiTextureType_REFLECTION,     "REFLECTION" },
                { aiTextureType_BASE_COLOR,     "BASE_COLOR" },
                { aiTextureType_UNKNOWN,        "UNKNOWN" },
            };

            for (const auto& tt : allTypes)
            {
                unsigned int count = material->GetTextureCount(tt.type);
                if (count > 0)
                {
                    aiString texPath;
                    material->GetTexture(tt.type, 0, &texPath);
                    VG_CORE_INFO("    Texture type {} count={} path='{}'", tt.name, count, texPath.C_Str());
                }
            }

            // --- Try to load diffuse texture from multiple possible types ---
            // FBX exporters are inconsistent: Blender uses DIFFUSE, Substance uses BASE_COLOR,
            // some older exporters use UNKNOWN, etc.
            static const aiTextureType diffuseTypes[] = {
                aiTextureType_DIFFUSE,
                aiTextureType_BASE_COLOR,
                aiTextureType_UNKNOWN,  // Some FBX exporters put textures here
            };

            bool textureLoaded = false;
            for (const auto& texType : diffuseTypes)
            {
                if (textureLoaded) break;
                if (material->GetTextureCount(texType) == 0) continue;

                aiString texPath;
                if (material->GetTexture(texType, 0, &texPath) != AI_SUCCESS) continue;

                VG_CORE_INFO("    Attempting to load texture from path: '{}'", texPath.C_Str());

                // Try embedded texture first
                const aiTexture* embeddedTex = scene->GetEmbeddedTexture(texPath.C_Str());

                if (embeddedTex)
                {
                    VG_CORE_INFO("    Found embedded texture: {}x{}, format='{}'",
                        embeddedTex->mWidth, embeddedTex->mHeight, embeddedTex->achFormatHint);

                    auto texture = LoadEmbeddedTexture(embeddedTex);
                    if (texture)
                    {
                        vMaterial->SetTexture("DiffuseTexture", texture);
                        VG_CORE_INFO("    SUCCESS: Loaded embedded diffuse texture for material '{}'", material->GetName().C_Str());
                        textureLoaded = true;
                    }
                    else
                    {
                        VG_CORE_ERROR("    FAILED: Could not decode embedded texture for material '{}'", material->GetName().C_Str());
                    }
                }
                else
                {
                    // External texture file
                    std::filesystem::path fullPath = std::filesystem::path(modelDirectory) / texPath.C_Str();
                    VG_CORE_INFO("    Trying external file: '{}'", fullPath.string());

                    auto texture = LoadTextureFromFile(fullPath.string());
                    if (texture)
                    {
                        vMaterial->SetTexture("DiffuseTexture", texture);
                        VG_CORE_INFO("    SUCCESS: Loaded external diffuse texture for material '{}'", material->GetName().C_Str());
                        textureLoaded = true;
                    }
                }
            }

            if (!textureLoaded)
            {
                VG_CORE_WARN("    No diffuse texture found for material '{}' — will use default white", material->GetName().C_Str());
            }

            staticMesh->AddMaterial(vMaterial);
        }
    }

    std::shared_ptr<Texture> StaticMeshLoader::LoadTextureFromFile(const std::string& path)
    {
        if (!std::filesystem::exists(path))
        {
            VG_CORE_WARN("StaticMeshLoader: Texture file not found: {}", path);
            return nullptr;
        }

        int width, height, channels;
        stbi_set_flip_vertically_on_load(0); // DX12: top-left origin, same as stb default
        stbi_uc* data = stbi_load(path.c_str(), &width, &height, &channels, 4); // Force RGBA

        if (!data)
        {
            VG_CORE_ERROR("StaticMeshLoader: Failed to decode texture '{}'", path);
            return nullptr;
        }

        auto texture = UploadTextureToGPU(data, width, height, path);
        stbi_image_free(data);
        return texture;
    }

    std::shared_ptr<Texture> StaticMeshLoader::LoadEmbeddedTexture(const aiTexture* aiTex)
    {
        if (!aiTex) return nullptr;

        int width, height, channels;

        if (aiTex->mHeight == 0)
        {
            // Compressed format (PNG/JPG stored as a blob)
            stbi_uc* data = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc*>(aiTex->pcData),
                aiTex->mWidth, // mWidth = byte count for compressed textures
                &width, &height, &channels, 4);

            if (!data)
            {
                VG_CORE_ERROR("StaticMeshLoader: Failed to decode embedded texture");
                return nullptr;
            }

            auto texture = UploadTextureToGPU(data, width, height, "EmbeddedTexture");
            stbi_image_free(data);
            return texture;
        }
        else
        {
            // Uncompressed ARGB8888 — convert to RGBA
            width = aiTex->mWidth;
            height = aiTex->mHeight;

            std::vector<uint8_t> rgba(width * height * 4);
            for (int i = 0; i < width * height; i++)
            {
                rgba[i * 4 + 0] = aiTex->pcData[i].r;
                rgba[i * 4 + 1] = aiTex->pcData[i].g;
                rgba[i * 4 + 2] = aiTex->pcData[i].b;
                rgba[i * 4 + 3] = aiTex->pcData[i].a;
            }

            return UploadTextureToGPU(rgba.data(), width, height, "EmbeddedTexture");
        }
    }

    std::shared_ptr<Texture> StaticMeshLoader::UploadTextureToGPU(const uint8_t* data, int width, int height, const std::string& debugName)
    {
        nvrhi::TextureDesc desc;
        desc.width  = width;
        desc.height = height;
        desc.format = nvrhi::Format::RGBA8_UNORM;
        desc.debugName = debugName;
        desc.initialState  = nvrhi::ResourceStates::ShaderResource;
        desc.keepInitialState = true;

        nvrhi::TextureHandle handle = m_Device->createTexture(desc);
        if (!handle)
        {
            VG_CORE_ERROR("StaticMeshLoader: Failed to create GPU texture '{}'", debugName);
            return nullptr;
        }

        m_UploadCommandList->open();
        m_UploadCommandList->writeTexture(handle, 0, 0, data, width * 4);
        m_UploadCommandList->close();
        m_Device->executeCommandList(m_UploadCommandList);

        return std::make_shared<Texture>(handle);
    }
}
