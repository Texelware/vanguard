#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Log.h"
#include <filesystem>

namespace Vanguard::core
{
    AssetManagerSubsystem::AssetManagerSubsystem() = default;
    AssetManagerSubsystem::~AssetManagerSubsystem() = default;

    void AssetManagerSubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing AssetManagerSubsystem...");
        
        // Define common asset type mappings
        m_ExtensionMap[".obj"] = EAssetType::Mesh;
        m_ExtensionMap[".fbx"] = EAssetType::Mesh;
        m_ExtensionMap[".gltf"] = EAssetType::Mesh;
        m_ExtensionMap[".glb"] = EAssetType::Mesh;
        m_ExtensionMap[".png"] = EAssetType::Texture;
        m_ExtensionMap[".jpg"] = EAssetType::Texture;
        m_ExtensionMap[".tga"] = EAssetType::Texture;
        m_ExtensionMap[".hdr"] = EAssetType::Texture;
        m_ExtensionMap[".hlsl"] = EAssetType::Shader;
        m_ExtensionMap[".vs"] = EAssetType::Shader;
        m_ExtensionMap[".ps"] = EAssetType::Shader;
        m_ExtensionMap[".cs"] = EAssetType::Shader;
        m_ExtensionMap[".gs"] = EAssetType::Shader;
        m_ExtensionMap[".hs"] = EAssetType::Shader;
        m_ExtensionMap[".ds"] = EAssetType::Shader;
        m_ExtensionMap[".lua"] = EAssetType::Script;

        VG_CORE_INFO("AssetManagerSubsystem: Configured default extensions.");
    }

    void AssetManagerSubsystem::Shutdown()
    {
        m_LoadedAssets.clear();
        m_Loaders.clear();
        VG_CORE_INFO("Shutting down AssetManagerSubsystem...");
    }

    void AssetManagerSubsystem::Tick(float DeltaTime)
    {
        // Could perform async loading tasks here
    }

    void AssetManagerSubsystem::RegisterLoader(EAssetType type, Ref<AssetLoader> loader)
    {
        if (loader)
        {
            m_Loaders[type] = loader;
            VG_CORE_INFO("AssetManagerSubsystem: Registered loader for type: {}", AssetTypeToString(type));
        }
    }

    Ref<Asset> AssetManagerSubsystem::LoadAssetInternal(const std::string& path)
    {
        // Check cache first
        auto it = m_LoadedAssets.find(path);
        if (it != m_LoadedAssets.end())
        {
            return it->second;
        }

        std::filesystem::path fsPath(path);
        if (!std::filesystem::exists(fsPath))
        {
            VG_CORE_ERROR("AssetManagerSubsystem: File Not Found: {}", path);
            return nullptr;
        }

        std::string ext = fsPath.extension().string();
        EAssetType type = GetAssetTypeFromExtension(ext);

        auto loaderIt = m_Loaders.find(type);
        if (loaderIt != m_Loaders.end())
        {
            VG_CORE_INFO("Loading Asset: {} (Type: {})", path, AssetTypeToString(type));
            Ref<Asset> loadedAsset = loaderIt->second->Load(path);
            
            if (loadedAsset)
            {
                m_LoadedAssets[path] = loadedAsset;
                return loadedAsset;
            }
            else
            {
                VG_CORE_ERROR("AssetManagerSubsystem: Loader failed for: {}", path);
            }
        }
        else
        {
            VG_CORE_WARN("AssetManagerSubsystem: No loader registered for extension: {}", ext);
        }

        return nullptr;
    }

    EAssetType AssetManagerSubsystem::GetAssetTypeFromExtension(const std::string& ext)
    {
        auto it = m_ExtensionMap.find(ext);
        if (it != m_ExtensionMap.end())
        {
            return it->second;
        }
        return EAssetType::Unknown;
    }
}
