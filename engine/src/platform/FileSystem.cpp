#include "Vanguard/Platform/FileSystem.h"
#include "Vanguard/Core/Log.h"

// Platform-specific instance creation is handled in the respective platform .cpp files
    
namespace Vanguard::platform
{
    // ===== FileSystem Base Implementation =====

    void FileSystem::Initialize()
    {
        if (m_Initialized)
            return;

        m_ExecutableDirectory = GetExecutableDirectoryImpl();
        m_Initialized = true;
        
        VG_CORE_INFO("FileSystem: Executable directory: {}", m_ExecutableDirectory.string());
    }

    std::filesystem::path FileSystem::GetExecutableDirectory()
    {
        if (!m_Initialized)
            Initialize();
        return m_ExecutableDirectory;
    }

    std::filesystem::path FileSystem::GetEngineAssetsDirectory()
    {
        if (!m_Initialized)
            Initialize();
            
        // Engine internal assets (Editor icons, fonts, etc.)
        return m_ExecutableDirectory / "assets";
    }

    std::filesystem::path FileSystem::GetEngineAssetPath(const std::string& relativePath)
    {
        return (GetEngineAssetsDirectory() / relativePath).lexically_normal();
    }

    std::filesystem::path FileSystem::GetProjectContentDirectory()
    {
        if (!m_Initialized)
            Initialize();

        // Game/Project assets (Textures, Levels, etc.)
        return m_ExecutableDirectory / "content";
    }

    std::filesystem::path FileSystem::GetProjectAssetPath(const std::string& relativePath)
    {
        return (GetProjectContentDirectory() / relativePath).lexically_normal();
    }

    bool FileSystem::FileExists(const std::filesystem::path& path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
    }

}
