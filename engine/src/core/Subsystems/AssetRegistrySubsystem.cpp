#include "Vanguard/Core/Subsystems/AssetRegistrySubsystem.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/FileSystem.h"
#include <algorithm>
#include <random>
#include <chrono>

namespace Vanguard::core
{
    // ===== Asset Type Utilities =====
    
    const char* AssetTypeToString(EAssetType type)
    {
        switch (type)
        {
            case EAssetType::Unknown:        return "Unknown";
            case EAssetType::Texture:        return "Texture";
            case EAssetType::Material:       return "Material";
            case EAssetType::Mesh:           return "Mesh";
            case EAssetType::Audio:          return "Audio";
            case EAssetType::Animation:      return "Animation";
            case EAssetType::Skeleton:       return "Skeleton";
            case EAssetType::Blueprint:      return "Blueprint";
            case EAssetType::Script:         return "Script";
            case EAssetType::Level:          return "Level";
            case EAssetType::Prefab:         return "Prefab";
            case EAssetType::UIWidget:       return "UIWidget";
            case EAssetType::DataTable:      return "DataTable";
            case EAssetType::Shader:         return "Shader";
            case EAssetType::ShaderGraph:    return "ShaderGraph";
            case EAssetType::ParticleSystem: return "ParticleSystem";
            case EAssetType::Config:         return "Config";
            default:                         return "Unknown";
        }
    }

    EAssetType GetAssetTypeFromExtension(const std::string& extension)
    {
        // Normalize extension to lowercase
        std::string ext = extension;
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        // Remove leading dot if present
        if (!ext.empty() && ext[0] == '.')
        {
            ext = ext.substr(1);
        }

        // Texture formats
        if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "tga" || 
            ext == "bmp" || ext == "dds" || ext == "hdr" || ext == "exr" ||
            ext == "psd" || ext == "tif" || ext == "tiff" || ext == "webp")
        {
            return EAssetType::Texture;
        }

        // 3D Model formats
        if (ext == "fbx" || ext == "obj" || ext == "gltf" || ext == "glb" || 
            ext == "dae" || ext == "3ds" || ext == "blend" || ext == "ply" ||
            ext == "stl" || ext == "abc")
        {
            return EAssetType::Mesh;
        }

        // Audio formats
        if (ext == "wav" || ext == "mp3" || ext == "ogg" || ext == "flac" || 
            ext == "aiff" || ext == "aac" || ext == "wma" || ext == "m4a")
        {
            return EAssetType::Audio;
        }

        // Shader formats
        if (ext == "glsl" || ext == "hlsl" || ext == "vert" || ext == "frag" ||
            ext == "geom" || ext == "comp" || ext == "spv" || ext == "cso" ||
            ext == "shader" || ext == "fx")
        {
            return EAssetType::Shader;
        }

        // Script formats
        if (ext == "lua" || ext == "py" || ext == "cs" || ext == "cpp" || ext == "h")
        {
            return EAssetType::Script;
        }

        // Data formats
        if (ext == "json" || ext == "xml" || ext == "yaml" || ext == "yml" || ext == "csv")
        {
            return EAssetType::DataTable;
        }

        // Config formats
        if (ext == "ini" || ext == "cfg" || ext == "config" || ext == "toml")
        {
            return EAssetType::Config;
        }

        // Vanguard-specific formats (extensible)
        if (ext == "vmat" || ext == "material")
        {
            return EAssetType::Material;
        }
        if (ext == "vlevel" || ext == "level" || ext == "map")
        {
            return EAssetType::Level;
        }
        if (ext == "vprefab" || ext == "prefab")
        {
            return EAssetType::Prefab;
        }
        if (ext == "vbp" || ext == "blueprint")
        {
            return EAssetType::Blueprint;
        }
        if (ext == "vanim" || ext == "anim")
        {
            return EAssetType::Animation;
        }
        if (ext == "vskel" || ext == "skeleton")
        {
            return EAssetType::Skeleton;
        }
        if (ext == "vui" || ext == "widget")
        {
            return EAssetType::UIWidget;
        }
        if (ext == "vfx" || ext == "particle")
        {
            return EAssetType::ParticleSystem;
        }
        if (ext == "vshadergraph" || ext == "shadergraph")
        {
            return EAssetType::ShaderGraph;
        }

        return EAssetType::Unknown;
    }

    // ===== Subsystem Interface =====
    
    void AssetRegistrySubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing AssetRegistrySubsystem...");

        // Try to get reference to ProjectSubsystem (editor mode)
        // Note: GetDependency works for optional dependencies too - it just returns nullptr if not available
        m_ProjectSubsystem = GetDependency<ProjectSubsystem>();
        
        if (m_ProjectSubsystem)
        {
            // ===== EDITOR MODE =====
            VG_CORE_INFO("AssetRegistrySubsystem: Running in EDITOR mode");
            
            // Subscribe to project path changes
            m_ProjectChangedHandle = m_ProjectSubsystem->OnProjectPathChanged.AddRaw(
                this, &AssetRegistrySubsystem::OnProjectPathChanged
            );

            // If a project is already loaded, scan it
            if (m_ProjectSubsystem->HasProjectLoaded())
            {
                m_ContentDirectory = m_ProjectSubsystem->GetContentDirectory();
                VG_CORE_INFO("Project already loaded, content directory: {}", m_ContentDirectory.string());
                ScanContentDirectory(true);
            }
        }
        else
        {
            // ===== SHIPPED GAME MODE =====
            VG_CORE_INFO("AssetRegistrySubsystem: Running in SHIPPED GAME mode");
            
            // Use fallback content directory relative to executable
            // In shipped games, content is typically packaged alongside the executable
            m_ContentDirectory = platform::FileSystem::Get().GetProjectContentDirectory();
            
            // Disable file watching in shipped games (no hot-reload needed, improves performance)
            SetFileWatchingEnabled(false);
            
            if (platform::FileSystem::Get().DirectoryExists(m_ContentDirectory))
            {
                VG_CORE_INFO("Shipped game content directory: {}", m_ContentDirectory.string());
                ScanContentDirectory(true);
            }
            else
            {
                VG_CORE_WARN("Content directory not found: {}. Asset registry will be empty.", 
                    m_ContentDirectory.string());
            }
        }

        VG_CORE_INFO("AssetRegistrySubsystem initialized successfully");
    }

    void AssetRegistrySubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down AssetRegistrySubsystem...");

        // Unsubscribe from project events
        if (m_ProjectSubsystem && m_ProjectChangedHandle.IsValid())
        {
            m_ProjectSubsystem->OnProjectPathChanged.Remove(m_ProjectChangedHandle);
            m_ProjectChangedHandle.Reset();
        }

        // Clear all data
        ClearRegistry();

        VG_CORE_INFO("AssetRegistrySubsystem shutdown complete");
    }

    void AssetRegistrySubsystem::Tick(float DeltaTime)
    {
        // File watching for hot-reload
        if (m_FileWatchingEnabled && !m_ContentDirectory.empty())
        {
            m_TimeSinceLastWatch += DeltaTime;
            
            if (m_TimeSinceLastWatch >= m_FileWatchInterval)
            {
                m_TimeSinceLastWatch = 0.0f;
                CheckForModifications();
            }
        }

        // Process any pending changes
        ProcessPendingChanges();
    }

    // ===== Registry Operations =====
    
    size_t AssetRegistrySubsystem::ScanContentDirectory(bool bForceFullRescan)
    {
        if (m_ContentDirectory.empty())
        {
            VG_CORE_WARN("AssetRegistrySubsystem: Cannot scan - no content directory set");
            return 0;
        }

        if (!platform::FileSystem::Get().DirectoryExists(m_ContentDirectory))
        {
            VG_CORE_WARN("AssetRegistrySubsystem: Content directory does not exist: {}", m_ContentDirectory.string());
            return 0;
        }

        VG_CORE_INFO("Scanning content directory: {}", m_ContentDirectory.string());

        if (bForceFullRescan)
        {
            ClearRegistry();
        }

        size_t assetsDiscovered = 0;
        std::error_code ec;

        // Recursively iterate through all files
        for (const auto& entry : std::filesystem::recursive_directory_iterator(m_ContentDirectory, ec))
        {
            if (ec)
            {
                VG_CORE_WARN("AssetRegistrySubsystem: Error iterating directory: {}", ec.message());
                ec.clear();
                continue;
            }

            if (entry.is_regular_file())
            {
                if (RegisterAsset(entry.path()))
                {
                    ++assetsDiscovered;
                }
            }
        }

        VG_CORE_INFO("AssetRegistrySubsystem: Discovered {} assets", assetsDiscovered);
        
        // Broadcast scan complete
        OnAssetRegistryScanned.Broadcast(assetsDiscovered);

        return assetsDiscovered;
    }

    AssetMetadata* AssetRegistrySubsystem::RegisterAsset(const std::filesystem::path& absolutePath)
    {
        if (!std::filesystem::exists(absolutePath))
        {
            VG_CORE_WARN("AssetRegistrySubsystem: Cannot register non-existent file: {}", absolutePath.string());
            return nullptr;
        }

        // Create virtual path
        std::string virtualPath = CreateVirtualPath(absolutePath);
        if (virtualPath.empty())
        {
            VG_CORE_WARN("AssetRegistrySubsystem: File outside content directory: {}", absolutePath.string());
            return nullptr;
        }

        // Check if already registered
        auto existingIt = m_AssetsByPath.find(virtualPath);
        if (existingIt != m_AssetsByPath.end())
        {
            // Update existing metadata
            UpdateAssetMetadata(existingIt->second);
            return &existingIt->second;
        }

        // Create new metadata
        AssetMetadata metadata;
        metadata.Id.UUID = GenerateAssetUUID();
        metadata.Id.VirtualPath = virtualPath;
        metadata.AbsolutePath = absolutePath;
        metadata.RelativePath = std::filesystem::relative(absolutePath, m_ContentDirectory);
        metadata.Name = absolutePath.stem().string();
        metadata.FileExtension = absolutePath.extension().string();
        metadata.Type = GetAssetTypeFromExtension(metadata.FileExtension);
        
        // Get file info
        std::error_code ec;
        metadata.FileSize = std::filesystem::file_size(absolutePath, ec);
        if (ec)
        {
            metadata.FileSize = 0;
        }
        
        auto lastWriteTime = std::filesystem::last_write_time(absolutePath, ec);
        if (!ec)
        {
            // Convert file_time_type to system_clock::time_point
            auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                lastWriteTime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()
            );
            metadata.LastModified = sctp;
        }

        // Add to primary storage
        auto [it, inserted] = m_AssetsByPath.emplace(virtualPath, std::move(metadata));
        if (!inserted)
        {
            VG_CORE_ERROR("AssetRegistrySubsystem: Failed to insert asset: {}", virtualPath);
            return nullptr;
        }

        AssetMetadata& storedMetadata = it->second;

        // Update indices
        m_UUIDToPath[storedMetadata.Id.UUID] = virtualPath;
        m_AssetsByType[storedMetadata.Type].push_back(virtualPath);

        // Broadcast discovery
        OnAssetDiscovered.Broadcast(virtualPath, storedMetadata.Type);

        VG_CORE_INFO("Registered asset: {} [{}]", storedMetadata.Name, AssetTypeToString(storedMetadata.Type));

        return &storedMetadata;
    }

    bool AssetRegistrySubsystem::UnregisterAsset(const std::string& virtualPath)
    {
        auto it = m_AssetsByPath.find(virtualPath);
        if (it == m_AssetsByPath.end())
        {
            return false;
        }

        const AssetMetadata& metadata = it->second;

        // Remove from UUID index
        m_UUIDToPath.erase(metadata.Id.UUID);

        // Remove from type index
        auto& typeList = m_AssetsByType[metadata.Type];
        typeList.erase(std::remove(typeList.begin(), typeList.end(), virtualPath), typeList.end());

        // Broadcast removal
        OnAssetRemoved.Broadcast(virtualPath);

        // Remove from primary storage
        m_AssetsByPath.erase(it);

        VG_CORE_INFO("Unregistered asset: {}", virtualPath);

        return true;
    }

    void AssetRegistrySubsystem::ClearRegistry()
    {
        m_AssetsByPath.clear();
        m_UUIDToPath.clear();
        m_AssetsByType.clear();
        
        VG_CORE_INFO("AssetRegistrySubsystem cleared");
    }

    // ===== Asset Lookup =====
    
    const AssetMetadata* AssetRegistrySubsystem::GetAssetByPath(const std::string& virtualPath) const
    {
        auto it = m_AssetsByPath.find(virtualPath);
        return (it != m_AssetsByPath.end()) ? &it->second : nullptr;
    }

    AssetMetadata* AssetRegistrySubsystem::GetAssetByPath(const std::string& virtualPath)
    {
        auto it = m_AssetsByPath.find(virtualPath);
        return (it != m_AssetsByPath.end()) ? &it->second : nullptr;
    }

    const AssetMetadata* AssetRegistrySubsystem::GetAssetByUUID(uint64_t uuid) const
    {
        auto pathIt = m_UUIDToPath.find(uuid);
        if (pathIt == m_UUIDToPath.end())
        {
            return nullptr;
        }
        return GetAssetByPath(pathIt->second);
    }

    AssetMetadata* AssetRegistrySubsystem::GetAssetByUUID(uint64_t uuid)
    {
        auto pathIt = m_UUIDToPath.find(uuid);
        if (pathIt == m_UUIDToPath.end())
        {
            return nullptr;
        }
        return GetAssetByPath(pathIt->second);
    }

    std::vector<const AssetMetadata*> AssetRegistrySubsystem::GetAssetsByType(EAssetType type) const
    {
        std::vector<const AssetMetadata*> result;
        
        auto typeIt = m_AssetsByType.find(type);
        if (typeIt != m_AssetsByType.end())
        {
            result.reserve(typeIt->second.size());
            for (const auto& path : typeIt->second)
            {
                if (const auto* metadata = GetAssetByPath(path))
                {
                    result.push_back(metadata);
                }
            }
        }
        
        return result;
    }

    std::vector<const AssetMetadata*> AssetRegistrySubsystem::GetAssetsInDirectory(const std::string& virtualDirectory) const
    {
        std::vector<const AssetMetadata*> result;
        
        for (const auto& [path, metadata] : m_AssetsByPath)
        {
            // Check if the asset's parent directory matches
            std::filesystem::path assetDir = std::filesystem::path(path).parent_path();
            if (assetDir.string() == virtualDirectory)
            {
                result.push_back(&metadata);
            }
        }
        
        return result;
    }

    std::vector<const AssetMetadata*> AssetRegistrySubsystem::GetAllAssets() const
    {
        std::vector<const AssetMetadata*> result;
        result.reserve(m_AssetsByPath.size());
        
        for (const auto& [path, metadata] : m_AssetsByPath)
        {
            result.push_back(&metadata);
        }
        
        return result;
    }

    bool AssetRegistrySubsystem::AssetExists(const std::string& virtualPath) const
    {
        return m_AssetsByPath.find(virtualPath) != m_AssetsByPath.end();
    }

    size_t AssetRegistrySubsystem::GetAssetCount() const
    {
        return m_AssetsByPath.size();
    }

    size_t AssetRegistrySubsystem::GetAssetCountByType(EAssetType type) const
    {
        auto it = m_AssetsByType.find(type);
        return (it != m_AssetsByType.end()) ? it->second.size() : 0;
    }

    // ===== Dependency Management =====
    
    void AssetRegistrySubsystem::AddDependency(const std::string& dependentPath, const std::string& dependencyPath)
    {
        auto* dependent = GetAssetByPath(dependentPath);
        auto* dependency = GetAssetByPath(dependencyPath);
        
        if (!dependent || !dependency)
        {
            VG_CORE_WARN("AssetRegistrySubsystem: Cannot add dependency - asset not found");
            return;
        }

        // Add to dependent's dependencies
        auto& deps = dependent->Dependencies;
        if (std::find(deps.begin(), deps.end(), dependency->Id) == deps.end())
        {
            deps.push_back(dependency->Id);
        }

        // Add to dependency's referencers
        auto& refs = dependency->Referencers;
        if (std::find(refs.begin(), refs.end(), dependent->Id) == refs.end())
        {
            refs.push_back(dependent->Id);
        }
    }

    void AssetRegistrySubsystem::RemoveDependency(const std::string& dependentPath, const std::string& dependencyPath)
    {
        auto* dependent = GetAssetByPath(dependentPath);
        auto* dependency = GetAssetByPath(dependencyPath);
        
        if (!dependent || !dependency)
        {
            return;
        }

        // Remove from dependent's dependencies
        auto& deps = dependent->Dependencies;
        deps.erase(std::remove(deps.begin(), deps.end(), dependency->Id), deps.end());

        // Remove from dependency's referencers
        auto& refs = dependency->Referencers;
        refs.erase(std::remove(refs.begin(), refs.end(), dependent->Id), refs.end());
    }

    std::vector<const AssetMetadata*> AssetRegistrySubsystem::GetDependencies(const std::string& virtualPath) const
    {
        std::vector<const AssetMetadata*> result;
        
        const auto* metadata = GetAssetByPath(virtualPath);
        if (!metadata)
        {
            return result;
        }

        result.reserve(metadata->Dependencies.size());
        for (const auto& depId : metadata->Dependencies)
        {
            if (const auto* dep = GetAssetByUUID(depId.UUID))
            {
                result.push_back(dep);
            }
        }
        
        return result;
    }

    std::vector<const AssetMetadata*> AssetRegistrySubsystem::GetReferencers(const std::string& virtualPath) const
    {
        std::vector<const AssetMetadata*> result;
        
        const auto* metadata = GetAssetByPath(virtualPath);
        if (!metadata)
        {
            return result;
        }

        result.reserve(metadata->Referencers.size());
        for (const auto& refId : metadata->Referencers)
        {
            if (const auto* ref = GetAssetByUUID(refId.UUID))
            {
                result.push_back(ref);
            }
        }
        
        return result;
    }

    // ===== Path Utilities =====
    
    std::string AssetRegistrySubsystem::ToVirtualPath(const std::filesystem::path& absolutePath) const
    {
        return CreateVirtualPath(absolutePath);
    }

    std::filesystem::path AssetRegistrySubsystem::ToAbsolutePath(const std::string& virtualPath) const
    {
        if (virtualPath.empty() || m_ContentDirectory.empty())
        {
            return {};
        }

        // Accept both "/content" and "/content/" prefixes
        if (virtualPath == "/content" || virtualPath == "/content/")
        {
            return m_ContentDirectory;
        }

        // Virtual paths start with "/content/" (lowercase)
        const std::string contentPrefix = "/content/";
        if (virtualPath.rfind(contentPrefix, 0) != 0)
        {
            return {};
        }

        // Defensive check: ensure virtualPath is long enough before substr
        if (virtualPath.length() <= contentPrefix.length())
        {
            // virtualPath is exactly "/content/" or shorter, no relative part
            return m_ContentDirectory;
        }

        std::string relativePart = virtualPath.substr(contentPrefix.length());
        return m_ContentDirectory / relativePart;
    }

    // ===== File Watching =====
    
    void AssetRegistrySubsystem::SetFileWatchingEnabled(bool bEnable)
    {
        m_FileWatchingEnabled = bEnable;
        VG_CORE_INFO("AssetRegistrySubsystem: File watching {}", bEnable ? "enabled" : "disabled");
    }

    void AssetRegistrySubsystem::ProcessPendingChanges()
    {
        std::vector<PendingChange> changes;
        
        {
            std::lock_guard<std::mutex> lock(m_PendingChangesMutex);
            changes = std::move(m_PendingChanges);
            m_PendingChanges.clear();
        }

        for (const auto& change : changes)
        {
            switch (change.ChangeType)
            {
                case PendingChange::Type::Added:
                {
                    auto absPath = ToAbsolutePath(change.Path);
                    if (!absPath.empty())
                    {
                        RegisterAsset(absPath);
                    }
                    break;
                }
                case PendingChange::Type::Modified:
                    OnAssetModified.Broadcast(change.Path);
                    break;
                    
                case PendingChange::Type::Removed:
                    UnregisterAsset(change.Path);
                    break;
                    
                case PendingChange::Type::Renamed:
                    OnAssetRenamed.Broadcast(change.OldPath, change.Path);
                    break;
            }
        }
    }

    // ===== Internal Methods =====
    
    uint64_t AssetRegistrySubsystem::GenerateAssetUUID()
    {
        // Use a combination of timestamp and random number for uniqueness
        static std::random_device rd;
        static std::mt19937_64 gen(rd());
        static std::uniform_int_distribution<uint64_t> dis;
        
        // Combine timestamp with random to ensure uniqueness
        auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        uint64_t uuid = (static_cast<uint64_t>(now) << 16) | (dis(gen) & 0xFFFF);
        
        // Ensure uniqueness in current registry
        while (m_UUIDToPath.find(uuid) != m_UUIDToPath.end())
        {
            uuid = (static_cast<uint64_t>(now) << 16) | (dis(gen) & 0xFFFF);
        }
        
        return uuid;
    }

    std::string AssetRegistrySubsystem::CreateVirtualPath(const std::filesystem::path& absolutePath) const
    {
        if (m_ContentDirectory.empty())
        {
            return "";
        }

        std::error_code ec;
        std::filesystem::path relativePath = std::filesystem::relative(absolutePath, m_ContentDirectory, ec);
        
        if (ec || relativePath.empty() || relativePath.string().find("..") == 0)
        {
            // File is outside content directory
            return "";
        }

        // Create virtual path with consistent forward slashes (lowercase content)
        std::string virtualPath = "/content/" + relativePath.string();
        
        // Normalize to forward slashes
        std::replace(virtualPath.begin(), virtualPath.end(), '\\', '/');
        
        return virtualPath;
    }

    void AssetRegistrySubsystem::UpdateAssetMetadata(AssetMetadata& metadata)
    {
        if (!std::filesystem::exists(metadata.AbsolutePath))
        {
            metadata.IsDeleted = true;
            return;
        }

        std::error_code ec;
        
        // Update file size
        metadata.FileSize = std::filesystem::file_size(metadata.AbsolutePath, ec);
        if (ec)
        {
            metadata.FileSize = 0;
        }

        // Update last modified time
        auto lastWriteTime = std::filesystem::last_write_time(metadata.AbsolutePath, ec);
        if (!ec)
        {
            auto sctp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
                lastWriteTime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now()
            );
            
            // Check if modified
            if (sctp != metadata.LastModified)
            {
                metadata.LastModified = sctp;
                metadata.IsDirty = true;
                
                // Queue modification event
                std::lock_guard<std::mutex> lock(m_PendingChangesMutex);
                m_PendingChanges.push_back({
                    PendingChange::Type::Modified,
                    metadata.Id.VirtualPath,
                    ""
                });
            }
        }
    }

    void AssetRegistrySubsystem::CheckForModifications()
    {
        if (m_ContentDirectory.empty())
        {
            return;
        }

        // Track which files still exist
        std::unordered_set<std::string> existingPaths;

        // Check for new and modified files
        std::error_code ec;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(m_ContentDirectory, ec))
        {
            if (ec)
            {
                ec.clear();
                continue;
            }

            if (!entry.is_regular_file())
            {
                continue;
            }

            std::string virtualPath = CreateVirtualPath(entry.path());
            if (virtualPath.empty())
            {
                continue;
            }

            existingPaths.insert(virtualPath);

            auto* metadata = GetAssetByPath(virtualPath);
            if (metadata)
            {
                // Existing asset - check for modifications
                UpdateAssetMetadata(*metadata);
            }
            else
            {
                // New asset - queue for registration
                std::lock_guard<std::mutex> lock(m_PendingChangesMutex);
                m_PendingChanges.push_back({
                    PendingChange::Type::Added,
                    virtualPath,
                    ""
                });
            }
        }

        // Check for deleted files
        for (const auto& [path, metadata] : m_AssetsByPath)
        {
            if (existingPaths.find(path) == existingPaths.end())
            {
                std::lock_guard<std::mutex> lock(m_PendingChangesMutex);
                m_PendingChanges.push_back({
                    PendingChange::Type::Removed,
                    path,
                    ""
                });
            }
        }
    }

    void AssetRegistrySubsystem::OnProjectPathChanged(const std::filesystem::path& newPath)
    {
        VG_CORE_INFO("AssetRegistrySubsystem: Project path changed to {}", newPath.string());
        
        // Update content directory
        if (m_ProjectSubsystem)
        {
            m_ContentDirectory = m_ProjectSubsystem->GetContentDirectory();
        }
        else
        {
            m_ContentDirectory = newPath / "content";
        }

        // Rescan with the new path
        ScanContentDirectory(true);
    }

} // namespace Vanguard::core
