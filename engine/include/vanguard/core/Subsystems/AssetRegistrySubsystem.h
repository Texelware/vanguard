#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Delegate.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"
#include <filesystem>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <chrono>
#include <mutex>

namespace Vanguard::core
{
    // ===== Asset Type Enumeration =====
    /**
     * @brief Primary asset type categories
     * 
     * Defines the major asset types recognized by the engine.
     * Used for filtering, categorization, and specialized handling.
     */
    enum class EAssetType : uint8_t
    {
        Unknown = 0,
        
        // Visual Assets
        Texture,        // 2D textures (PNG, JPG, TGA, DDS, etc.)
        Material,       // Material definitions
        Mesh,           // 3D geometry (FBX, OBJ, GLTF, etc.)
        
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

    /**
     * @brief Get asset type from file extension
     */
    EAssetType GetAssetTypeFromExtension(const std::string& extension);

    // ===== Asset Identifier =====
    /**
     * @brief Unique identifier for an asset
     * 
     * Uses a combination of UUID (for stable references across sessions)
     * and virtual path (for human-readable identification).
     */
    struct AssetId
    {
        uint64_t UUID = 0;          // Unique identifier (persistent across sessions)
        std::string VirtualPath;    // Engine-relative path (e.g., "/Content/Textures/Player.png")

        bool IsValid() const { return UUID != 0 && !VirtualPath.empty(); }
        
        bool operator==(const AssetId& other) const { return UUID == other.UUID; }
        bool operator!=(const AssetId& other) const { return UUID != other.UUID; }
    };

    /**
     * @brief Hash function for AssetId (for use in unordered containers)
     */
    struct AssetIdHash
    {
        size_t operator()(const AssetId& id) const
        {
            return std::hash<uint64_t>()(id.UUID);
        }
    };

    // ===== Asset Metadata =====
    /**
     * @brief Complete metadata for a registered asset
     * 
     * Contains all information needed to identify, locate, and manage an asset.
     * This is the primary data structure stored in the registry.
     */
    struct AssetMetadata
    {
        // Identity
        AssetId Id;                             // Unique identifier
        std::string Name;                       // Display name (filename without extension)
        EAssetType Type = EAssetType::Unknown;  // Asset type category
        
        // Location
        std::filesystem::path AbsolutePath;     // Full filesystem path
        std::filesystem::path RelativePath;     // Path relative to content directory
        
        // File Information
        size_t FileSize = 0;                    // Size in bytes
        std::chrono::system_clock::time_point LastModified;  // Last modification time
        std::string FileExtension;              // File extension (lowercase, with dot)
        
        // Dependencies (other assets this asset references)
        std::vector<AssetId> Dependencies;
        
        // Referencers (assets that depend on this asset)
        std::vector<AssetId> Referencers;
        
        // Status
        bool IsLoaded = false;                  // Currently loaded in memory
        bool IsDirty = false;                   // Modified since last save
        bool IsDeleted = false;                 // Marked for deletion (pending cleanup)
        
        // Thumbnails & Previews (future extension point)
        // std::vector<uint8_t> ThumbnailData;
        
        bool IsValid() const { return Id.IsValid() && std::filesystem::exists(AbsolutePath); }
    };

    // ===== Asset Registry Subsystem =====
    /**
     * @brief Central registry for all project assets
     * 
     * The AssetRegistrySubsystem is responsible for:
     * - Discovering and cataloging all assets in the project content directory
     * - Maintaining metadata about each asset (type, size, dependencies)
     * - Providing fast lookup by path, UUID, or type
     * - Tracking asset dependencies and references
     * - Detecting file changes for hot-reload support
     * - Notifying listeners when assets are added, modified, or removed
     * 
     * Architecture Notes:
     * - Works in conjunction with ProjectSubsystem to know where to scan
     * - Does NOT handle actual asset loading (that's the job of AssetManager/Loaders)
     * - Designed for editor use (full metadata) but also runtime (minimal footprint mode)
     * 
     * Usage:
     * @code
     * auto& registry = SubsystemManager::Get().GetSubsystem<AssetRegistrySubsystem>();
     * 
     * // Find all textures
     * auto textures = registry.GetAssetsByType(EAssetType::Texture);
     * 
     * // Get specific asset
     * if (auto* metadata = registry.GetAssetByPath("/Content/Textures/Player.png"))
     * {
     *     VG_INFO("Found asset: {}, Size: {} bytes", metadata->Name, metadata->FileSize);
     * }
     * 
     * // Listen for changes
     * registry.OnAssetModified.AddLambda([](const std::string& path) {
     *     VG_INFO("Asset modified: {}", path);
     * });
     * @endcode
     */
    class AssetRegistrySubsystem : public Subsystem
    {
    public:
        // ===== Delegate Types (defined inside namespace, after EAssetType) =====
        using FOnAssetRegistryScanned = MulticastDelegate<size_t>;
        using FOnAssetDiscovered = MulticastDelegate<const std::string&, EAssetType>;
        using FOnAssetModified = MulticastDelegate<const std::string&>;
        using FOnAssetRemoved = MulticastDelegate<const std::string&>;
        using FOnAssetRenamed = MulticastDelegate<const std::string&, const std::string&>;

    public:
        AssetRegistrySubsystem() = default;
        ~AssetRegistrySubsystem() override = default;

        // ===== Subsystem Interface =====
        void Initialize() override;
        void Shutdown() override;
        void Tick(float DeltaTime) override;
        int32_t GetTickPriority() const override { return 100; }  // After ProjectSubsystem (if present)
        const char* GetSubsystemName() const override { return "AssetRegistrySubsystem"; }
        
        /**
         * @brief Declare optional dependency on ProjectSubsystem
         * In editor mode, ProjectSubsystem provides the content directory.
         * In shipped games, this dependency won't be available.
         */
        std::vector<std::type_index> GetDependencies() const override
        {
            return { DependsOn<ProjectSubsystem>() };
        }

        // ===== Registry Operations =====
        
        /**
         * @brief Scan the project content directory for all assets
         * 
         * Performs a full recursive scan of the content directory,
         * registering any new assets and updating metadata for existing ones.
         * This operation can be expensive for large projects.
         * 
         * @param bForceFullRescan If true, clears existing registry before scanning
         * @return Number of assets discovered
         */
        size_t ScanContentDirectory(bool bForceFullRescan = false);

        /**
         * @brief Register a single asset file
         * 
         * Adds or updates an asset in the registry.
         * Automatically determines asset type from extension.
         * 
         * @param absolutePath Full filesystem path to the asset
         * @return Pointer to registered metadata, or nullptr on failure
         */
        AssetMetadata* RegisterAsset(const std::filesystem::path& absolutePath);

        /**
         * @brief Unregister an asset from the registry
         * 
         * Removes the asset from all indices. Does NOT delete the file.
         * 
         * @param virtualPath Engine-relative path
         * @return true if asset was removed
         */
        bool UnregisterAsset(const std::string& virtualPath);

        /**
         * @brief Clear all registered assets
         */
        void ClearRegistry();

        // ===== Asset Lookup =====
        
        /**
         * @brief Get asset metadata by virtual path
         * @param virtualPath Engine-relative path (e.g., "/Content/Textures/Player.png")
         * @return Pointer to metadata, or nullptr if not found
         */
        const AssetMetadata* GetAssetByPath(const std::string& virtualPath) const;
        AssetMetadata* GetAssetByPath(const std::string& virtualPath);

        /**
         * @brief Get asset metadata by UUID
         * @param uuid Asset unique identifier
         * @return Pointer to metadata, or nullptr if not found
         */
        const AssetMetadata* GetAssetByUUID(uint64_t uuid) const;
        AssetMetadata* GetAssetByUUID(uint64_t uuid);

        /**
         * @brief Get all assets of a specific type
         * @param type Asset type to filter by
         * @return Vector of asset metadata pointers
         */
        std::vector<const AssetMetadata*> GetAssetsByType(EAssetType type) const;

        /**
         * @brief Get all assets in a specific directory (non-recursive)
         * @param virtualDirectory Virtual directory path
         * @return Vector of asset metadata pointers
         */
        std::vector<const AssetMetadata*> GetAssetsInDirectory(const std::string& virtualDirectory) const;

        /**
         * @brief Get all registered assets
         * @return Vector of all asset metadata pointers
         */
        std::vector<const AssetMetadata*> GetAllAssets() const;

        /**
         * @brief Check if an asset exists in the registry
         * @param virtualPath Engine-relative path
         * @return true if asset is registered
         */
        bool AssetExists(const std::string& virtualPath) const;

        /**
         * @brief Get total number of registered assets
         */
        size_t GetAssetCount() const;

        /**
         * @brief Get number of assets by type
         */
        size_t GetAssetCountByType(EAssetType type) const;

        // ===== Dependency Management =====
        
        /**
         * @brief Add a dependency relationship between assets
         * @param dependentPath The asset that depends on another
         * @param dependencyPath The asset being depended upon
         */
        void AddDependency(const std::string& dependentPath, const std::string& dependencyPath);

        /**
         * @brief Remove a dependency relationship
         */
        void RemoveDependency(const std::string& dependentPath, const std::string& dependencyPath);

        /**
         * @brief Get all assets that this asset depends on
         */
        std::vector<const AssetMetadata*> GetDependencies(const std::string& virtualPath) const;

        /**
         * @brief Get all assets that depend on this asset
         */
        std::vector<const AssetMetadata*> GetReferencers(const std::string& virtualPath) const;

        // ===== Path Utilities =====
        
        /**
         * @brief Convert absolute path to virtual path
         * @param absolutePath Full filesystem path
         * @return Virtual path, or empty string if outside content directory
         */
        std::string ToVirtualPath(const std::filesystem::path& absolutePath) const;

        /**
         * @brief Convert virtual path to absolute path
         * @param virtualPath Engine-relative path
         * @return Absolute filesystem path
         */
        std::filesystem::path ToAbsolutePath(const std::string& virtualPath) const;

        /**
         * @brief Get the content directory path
         */
        std::filesystem::path GetContentDirectory() const { return m_ContentDirectory; }

        // ===== File Watching =====
        
        /**
         * @brief Enable or disable file watching for hot-reload
         * @param bEnable Whether to enable file watching
         */
        void SetFileWatchingEnabled(bool bEnable);

        /**
         * @brief Check if file watching is enabled
         */
        bool IsFileWatchingEnabled() const { return m_FileWatchingEnabled; }

        /**
         * @brief Process pending file changes (internal, called during Tick)
         */
        void ProcessPendingChanges();

        // ===== Delegates =====
        
        /** Called when a full registry scan completes (param: total assets scanned) */
        FOnAssetRegistryScanned OnAssetRegistryScanned;
        
        /** Called when a new asset is discovered (params: path, type) */
        FOnAssetDiscovered OnAssetDiscovered;
        
        /** Called when an asset file is modified (param: path) */
        FOnAssetModified OnAssetModified;
        
        /** Called when an asset is removed from the registry (param: path) */
        FOnAssetRemoved OnAssetRemoved;
        
        /** Called when an asset is renamed (params: oldPath, newPath) */
        FOnAssetRenamed OnAssetRenamed;

    private:
        // ===== Internal Methods =====
        
        /**
         * @brief Generate a new unique asset UUID
         */
        uint64_t GenerateAssetUUID();

        /**
         * @brief Create virtual path from absolute path
         */
        std::string CreateVirtualPath(const std::filesystem::path& absolutePath) const;

        /**
         * @brief Update metadata from filesystem
         */
        void UpdateAssetMetadata(AssetMetadata& metadata);

        /**
         * @brief Check for file modifications since last scan
         */
        void CheckForModifications();

        /**
         * @brief Handle project path changed event
         */
        void OnProjectPathChanged(const std::filesystem::path& newPath);

        // ===== Data Storage =====
        
        // Primary storage: path -> metadata
        std::unordered_map<std::string, AssetMetadata> m_AssetsByPath;
        
        // Index: UUID -> path (for fast UUID lookup)
        std::unordered_map<uint64_t, std::string> m_UUIDToPath;
        
        // Index: type -> paths (for type filtering)
        std::unordered_map<EAssetType, std::vector<std::string>> m_AssetsByType;

        // Content directory root (cached from ProjectSubsystem)
        std::filesystem::path m_ContentDirectory;

        // UUID generation
        uint64_t m_NextUUID = 1;

        // File watching
        bool m_FileWatchingEnabled = true;
        float m_FileWatchInterval = 1.0f;  // Check every second
        float m_TimeSinceLastWatch = 0.0f;

        // Pending changes queue (for thread-safe modification detection)
        struct PendingChange
        {
            enum class Type { Added, Modified, Removed, Renamed };
            Type ChangeType;
            std::string Path;
            std::string OldPath;  // For renames
        };
        std::vector<PendingChange> m_PendingChanges;
        mutable std::mutex m_PendingChangesMutex;

        // Dependency reference to ProjectSubsystem
        ProjectSubsystem* m_ProjectSubsystem = nullptr;
        DelegateHandle m_ProjectChangedHandle;
    };

} // namespace Vanguard::core
