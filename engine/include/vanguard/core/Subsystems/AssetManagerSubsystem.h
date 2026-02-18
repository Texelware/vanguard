#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Asset.h"
#include "Vanguard/Core/AssetLoader.h"
#include <map>
#include <unordered_map>
#include <memory>
#include <string>

namespace Vanguard::core
{
    class AssetManagerSubsystem : public Subsystem
    {
    public:
        AssetManagerSubsystem();
        virtual ~AssetManagerSubsystem();

        // Subsystem Interface
        virtual void Initialize() override;
        virtual void Shutdown() override;
        virtual void Tick(float DeltaTime) override;
        virtual const char* GetSubsystemName() const override { return "AssetManagerSubsystem"; }
        virtual std::vector<std::type_index> GetDependencies() const override { return {}; }

        // Asset Management
        void RegisterLoader(EAssetType type, Ref<AssetLoader> loader);
        
        template<typename T>
        Ref<T> LoadAsset(const std::string& path)
        {
            Ref<Asset> asset = LoadAssetInternal(path);
            if (asset) return std::dynamic_pointer_cast<T>(asset);
            return nullptr;
        }

        Ref<Asset> LoadAssetInternal(const std::string& path);

        // Helper to guess type from extension
        EAssetType GetAssetTypeFromExtension(const std::string& ext);

    private:
        std::unordered_map<EAssetType, Ref<AssetLoader>> m_Loaders;
        std::unordered_map<std::string, Ref<Asset>> m_LoadedAssets; // Cache
        
        // Extension mapping
        std::unordered_map<std::string, EAssetType> m_ExtensionMap;
    };
}
