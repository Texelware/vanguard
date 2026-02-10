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

    // ===== Path Resolution =====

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
        return NormalizePath(GetEngineAssetsDirectory() / relativePath);
    }

    // ===== Project Path Management =====

    void FileSystem::SetProjectPath(const std::filesystem::path& projectPath)
    {
        m_ProjectPath = projectPath.empty() ? std::filesystem::path{} : NormalizePath(GetAbsolutePath(projectPath));
        
        if (m_ProjectPath.empty())
        {
            VG_CORE_INFO("FileSystem: Project path cleared");
        }
        else
        {
            VG_CORE_INFO("FileSystem: Project path set to: {}", m_ProjectPath.string());
        }
    }

    std::filesystem::path FileSystem::GetProjectPath() const
    {
        return m_ProjectPath;
    }

    bool FileSystem::HasProjectPath() const
    {
        return !m_ProjectPath.empty();
    }

    std::filesystem::path FileSystem::GetProjectContentDirectory()
    {
        if (!m_Initialized)
            Initialize();

        // Use project path if set, otherwise fall back to executable directory
        if (!m_ProjectPath.empty())
        {
            return m_ProjectPath / "content";
        }
        
        // Fallback: Game/Project assets relative to executable
        return m_ExecutableDirectory / "content";
    }

    std::filesystem::path FileSystem::GetProjectAssetPath(const std::string& relativePath)
    {
        return NormalizePath(GetProjectContentDirectory() / relativePath);
    }

    // ===== File Operations =====

    bool FileSystem::FileExists(const std::filesystem::path& path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
    }

    bool FileSystem::IsFile(const std::filesystem::path& path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
    }

    // ===== Directory Operations =====

    bool FileSystem::DirectoryExists(const std::filesystem::path& path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_directory(path);
    }

    bool FileSystem::IsDirectory(const std::filesystem::path& path)
    {
        return std::filesystem::exists(path) && std::filesystem::is_directory(path);
    }

    bool FileSystem::CreateDirectory(const std::filesystem::path& path)
    {
        std::error_code ec;
        
        // Already exists
        if (DirectoryExists(path))
        {
            return true;
        }
        
        bool result = std::filesystem::create_directory(path, ec);
        if (ec)
        {
            VG_CORE_ERROR("FileSystem: Failed to create directory '{}': {}", path.string(), ec.message());
            return false;
        }
        
        return result || DirectoryExists(path);
    }

    bool FileSystem::CreateDirectories(const std::filesystem::path& path)
    {
        std::error_code ec;
        
        // Already exists
        if (DirectoryExists(path))
        {
            return true;
        }
        
        bool result = std::filesystem::create_directories(path, ec);
        if (ec)
        {
            VG_CORE_ERROR("FileSystem: Failed to create directories '{}': {}", path.string(), ec.message());
            return false;
        }
        
        return result || DirectoryExists(path);
    }

    std::filesystem::path FileSystem::CreateFolder(const std::filesystem::path& parentPath, const std::string& baseName)
    {
        if (!DirectoryExists(parentPath))
        {
            VG_CORE_ERROR("FileSystem: Parent directory does not exist: '{}'", parentPath.string());
            return {};
        }

        // Generate a unique folder name
        std::filesystem::path newFolderPath = parentPath / baseName;
        int counter = 1;

        // If folder already exists, append a number
        while (DirectoryExists(newFolderPath))
        {
            newFolderPath = parentPath / (baseName + std::to_string(counter));
            counter++;
        }

        // Create the folder
        if (CreateDirectory(newFolderPath))
        {
            VG_CORE_INFO("FileSystem: Created folder: '{}'", newFolderPath.string());
            return newFolderPath;
        }

        return {};
    }

    bool FileSystem::RemoveAll(const std::filesystem::path& path)
    {
        std::error_code ec;
        
        if (!std::filesystem::exists(path))
        {
            return true; // Already doesn't exist
        }
        
        std::filesystem::remove_all(path, ec);
        if (ec)
        {
            VG_CORE_ERROR("FileSystem: Failed to remove '{}': {}", path.string(), ec.message());
            return false;
        }
        
        return true;
    }

    bool FileSystem::RenameFile(const std::filesystem::path& oldPath, const std::filesystem::path& newPath)
    {
        std::error_code ec;
        
        if (!std::filesystem::exists(oldPath))
        {
            VG_CORE_ERROR("FileSystem: Cannot rename - source path does not exist: '{}'", oldPath.string());
            return false;
        }
        
        if (std::filesystem::exists(newPath))
        {
            VG_CORE_ERROR("FileSystem: Cannot rename - destination path already exists: '{}'", newPath.string());
            return false;
        }
        
        std::filesystem::rename(oldPath, newPath, ec);
        if (ec)
        {
            VG_CORE_ERROR("FileSystem: Failed to rename '{}' to '{}': {}", oldPath.string(), newPath.string(), ec.message());
            return false;
        }
        
        return true;
    }

    std::vector<std::filesystem::path> FileSystem::GetFilesWithExtension(const std::filesystem::path& directory, const std::string& extension)
    {
        std::vector<std::filesystem::path> result;
        
        if (!DirectoryExists(directory))
        {
            return result;
        }
        
        // Normalize extension to include dot
        std::string normalizedExt = extension;
        if (!normalizedExt.empty() && normalizedExt[0] != '.')
        {
            normalizedExt = "." + normalizedExt;
        }
        
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(directory, ec))
        {
            if (ec)
            {
                VG_CORE_ERROR("FileSystem: Error iterating directory '{}': {}", directory.string(), ec.message());
                break;
            }
            
            if (entry.is_regular_file() && entry.path().extension().string() == normalizedExt)
            {
                result.push_back(entry.path());
            }
        }
        
        return result;
    }

    // ===== Path Utilities =====

    std::filesystem::path FileSystem::GetAbsolutePath(const std::filesystem::path& path)
    {
        if (path.empty())
        {
            return {};
        }
        return std::filesystem::absolute(path);
    }

    std::filesystem::path FileSystem::NormalizePath(const std::filesystem::path& path)
    {
        if (path.empty())
        {
            return {};
        }
        return path.lexically_normal();
    }

    std::filesystem::path FileSystem::JoinPath(const std::filesystem::path& base, const std::string& relative)
    {
        return base / relative;
    }

    std::filesystem::path FileSystem::GetParentPath(const std::filesystem::path& path)
    {
        return path.parent_path();
    }

    std::string FileSystem::GetExtension(const std::filesystem::path& path)
    {
        return path.extension().string();
    }

}
