#pragma once

#include "Vanguard/Core/Base.h"
#include <string>
#include <vector>
#include <cstdint>

namespace Vanguard::core
{
    // ===== Asset Type Enumeration =====
    /**
     * @brief Primary asset type categories
     */
    enum class EAssetType : uint8_t
    {
        Unknown = 0,
        
        // Visual Assets
        Texture,        // 2D textures (PNG, JPG, TGA, DDS, etc.)
        Material,       // Material definitions
        StaticMesh,     // 3D geometry (FBX, OBJ, GLTF, etc.)
        
        // Audio Assets
        Audio,          // Sound files (WAV, OGG, MP3, etc.)
        
        // Animation & Physics
        Animation,      // Animation clips
        Skeleton,       // Skeletal hierarchies
        
        // Scripting & Logic
        Blueprint,      // Visual scripting assets
        Script,         // Code/script files
        
        // Levels & Scenes
        Level,          // Level/Map files
        Prefab,         // Prefabricated object templates
        
        // UI & Data
        UIWidget,       // UI widget definitions
        DataTable,      // Data-driven tables (CSV, JSON)
        
        // Shaders
        Shader,         // Shader source/compiled
        ShaderGraph,    // Visual shader graphs
        
        // Effects
        ParticleSystem, // Particle effect definitions
        
        // Configuration
        Config,         // Configuration files
        
        Count           // Number of asset types (for iteration)
    };

    /**
     * @brief Convert asset type to human-readable string
     */
    const char* AssetTypeToString(EAssetType type);

    // ===== Base Asset Class =====
    class Asset
    {
    public:
        virtual ~Asset() = default;

        EAssetType GetType() const { return m_Type; }
        const std::string& GetPath() const { return m_Path; }

        virtual bool IsValid() const { return true; }

    protected:
        EAssetType m_Type = EAssetType::Unknown;
        std::string m_Path;
        
        friend class AssetManagerSubsystem;
    };
}
