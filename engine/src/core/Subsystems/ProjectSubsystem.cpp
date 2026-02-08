#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/FileSystem.h"
#include <fstream>

namespace Vanguard::core
{

    void ProjectSubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing ProjectSubsystem...");
        
        // Project starts with no project loaded
        m_ProjectName.clear();
        m_ProjectPath.clear();
        m_ProjectFilePath.clear();
        
        VG_CORE_INFO("ProjectSubsystem initialized (no project loaded)");
    }

    void ProjectSubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down ProjectSubsystem...");
        CloseProject();
    }

    bool ProjectSubsystem::CreateProject(const std::string& projectName, const std::filesystem::path& parentDirectory)
    {
        auto& fs = platform::FileSystem::Get();

        // Validate project name
        if (projectName.empty())
        {
            VG_CORE_ERROR("ProjectSubsystem: Cannot create project with empty name");
            return false;
        }

        // Check for invalid characters in project name
        const std::string invalidChars = "\\/:*?\"<>|";
        for (char c : projectName)
        {
            if (invalidChars.find(c) != std::string::npos)
            {
                VG_CORE_ERROR("ProjectSubsystem: Project name contains invalid character: '{}'", c);
                return false;
            }
        }

        // Validate parent directory using FileSystem
        if (!fs.DirectoryExists(parentDirectory))
        {
            VG_CORE_ERROR("ProjectSubsystem: Parent directory does not exist: {}", parentDirectory.string());
            return false;
        }

        // Create project directory path using FileSystem
        std::filesystem::path projectDir = fs.NormalizePath(fs.GetAbsolutePath(fs.JoinPath(parentDirectory, projectName)));
        
        // Check if project directory already exists
        if (fs.DirectoryExists(projectDir))
        {
            VG_CORE_ERROR("ProjectSubsystem: Project directory already exists: {}", projectDir.string());
            return false;
        }

        VG_CORE_INFO("ProjectSubsystem: Creating project '{}' at {}", projectName, projectDir.string());

        // Create project root directory using FileSystem
        if (!fs.CreateDirectories(projectDir))
        {
            VG_CORE_ERROR("ProjectSubsystem: Failed to create project directory");
            return false;
        }

        // Create content directory and subdirectories
        std::filesystem::path contentDir = fs.JoinPath(projectDir, "content");
        if (!CreateContentDirectories(contentDir))
        {
            // Cleanup on failure
            fs.RemoveAll(projectDir);
            return false;
        }

        // Create .vanguard project file
        std::filesystem::path projectFilePath = fs.JoinPath(projectDir, projectName + "." + PROJECT_FILE_EXTENSION);
        if (!WriteProjectFile(projectFilePath, projectName))
        {
            // Cleanup on failure
            fs.RemoveAll(projectDir);
            return false;
        }

        // Set as current project
        m_ProjectName = projectName;
        m_ProjectFilePath = projectFilePath;
        if (!SetProjectPath(projectDir))
        {
            return false;
        }

        VG_CORE_INFO("ProjectSubsystem: Project '{}' created successfully", projectName);
        
        // Broadcast creation event
        OnProjectCreated.Broadcast(m_ProjectName, m_ProjectPath);

        return true;
    }

    bool ProjectSubsystem::OpenProject(const std::filesystem::path& projectFilePath)
    {
        auto& fs = platform::FileSystem::Get();

        // Validate project file path using FileSystem
        if (!fs.FileExists(projectFilePath))
        {
            VG_CORE_ERROR("ProjectSubsystem: Project file does not exist: {}", projectFilePath.string());
            return false;
        }

        // Verify file extension using FileSystem
        std::string extension = fs.GetExtension(projectFilePath);
        if (extension != std::string(".") + PROJECT_FILE_EXTENSION)
        {
            VG_CORE_ERROR("ProjectSubsystem: Invalid project file extension. Expected .{}", PROJECT_FILE_EXTENSION);
            return false;
        }

        // Get project directory (parent of .vanguard file) using FileSystem
        std::filesystem::path projectDir = fs.NormalizePath(fs.GetAbsolutePath(fs.GetParentPath(projectFilePath)));

        // Validate that only ONE .vanguard file exists in the project root
        auto vanguardFiles = fs.GetFilesWithExtension(projectDir, PROJECT_FILE_EXTENSION);
        if (vanguardFiles.empty())
        {
            VG_CORE_ERROR("ProjectSubsystem: No .{} file found in project directory: {}", PROJECT_FILE_EXTENSION, projectDir.string());
            return false;
        }
        if (vanguardFiles.size() > 1)
        {
            VG_CORE_ERROR("ProjectSubsystem: Multiple .{} files found in project directory. Only one project file is allowed.", PROJECT_FILE_EXTENSION);
            VG_CORE_ERROR("ProjectSubsystem: Found {} project files:", vanguardFiles.size());
            for (const auto& file : vanguardFiles)
            {
                VG_CORE_ERROR("  - {}", file.filename().string());
            }
            return false;
        }

        // Verify the provided file matches the one found in directory
        std::filesystem::path foundProjectFile = fs.NormalizePath(fs.GetAbsolutePath(vanguardFiles[0]));
        std::filesystem::path providedProjectFile = fs.NormalizePath(fs.GetAbsolutePath(projectFilePath));
        if (foundProjectFile != providedProjectFile)
        {
            VG_CORE_WARN("ProjectSubsystem: Provided project file differs from the one in directory. Using: {}", foundProjectFile.string());
        }

        VG_CORE_INFO("ProjectSubsystem: Opening project from {}", projectFilePath.string());

        // Read and validate project file
        std::string projectName;
        if (!ReadProjectFile(projectFilePath, projectName))
        {
            return false;
        }

        // Verify content directory exists using FileSystem
        std::filesystem::path contentDir = fs.JoinPath(projectDir, "content");
        if (!fs.DirectoryExists(contentDir))
        {
            VG_CORE_WARN("ProjectSubsystem: Content directory missing, creating default structure...");
            if (!CreateContentDirectories(contentDir))
            {
                VG_CORE_ERROR("ProjectSubsystem: Failed to create content directories");
                return false;
            }
        }

        // Close any currently open project
        if (HasProjectLoaded())
        {
            CloseProject();
        }

        // Set as current project
        m_ProjectName = projectName;
        m_ProjectFilePath = fs.NormalizePath(fs.GetAbsolutePath(projectFilePath));
        if (!SetProjectPath(projectDir))
        {
            return false;
        }

        VG_CORE_INFO("ProjectSubsystem: Project '{}' opened successfully", projectName);
        
        // Broadcast open event
        OnProjectOpened.Broadcast(m_ProjectName, m_ProjectPath);

        return true;
    }

    void ProjectSubsystem::CloseProject()
    {
        if (!HasProjectLoaded())
        {
            return;
        }

        VG_CORE_INFO("ProjectSubsystem: Closing project '{}'", m_ProjectName);

        m_ProjectName.clear();
        m_ProjectPath.clear();
        m_ProjectFilePath.clear();

        // Clear FileSystem project path
        platform::FileSystem::Get().SetProjectPath({});

        // Broadcast change
        OnProjectPathChanged.Broadcast({});
    }

    bool ProjectSubsystem::SetProjectPath(const std::filesystem::path& projectPath)
    {
        auto& fs = platform::FileSystem::Get();

        // Validate the path exists and is a directory using FileSystem
        if (!projectPath.empty())
        {
            if (!fs.DirectoryExists(projectPath))
            {
                VG_CORE_ERROR("ProjectSubsystem: Project path does not exist or is not a directory: {}", projectPath.string());
                return false;
            }
        }

        // Normalize the path using FileSystem
        m_ProjectPath = projectPath.empty() ? std::filesystem::path{} : fs.NormalizePath(fs.GetAbsolutePath(projectPath));
        
        // Update the FileSystem's project path - THIS IS THE KEY INTEGRATION POINT
        fs.SetProjectPath(m_ProjectPath);
        
        if (m_ProjectPath.empty())
        {
            VG_CORE_INFO("ProjectSubsystem: Project unloaded");
        }
        else
        {
            VG_CORE_INFO("ProjectSubsystem: Project path set to: {}", m_ProjectPath.string());
        }
        
        // Broadcast the change to listeners
        OnProjectPathChanged.Broadcast(m_ProjectPath);
        
        return true;
    }

    bool ProjectSubsystem::CreateContentDirectories(const std::filesystem::path& contentDir)
    {
        auto& fs = platform::FileSystem::Get();

        // Create main content directory using FileSystem
        if (!fs.CreateDirectories(contentDir))
        {
            VG_CORE_ERROR("ProjectSubsystem: Failed to create content directory");
            return false;
        }

        // Create all default subdirectories using FileSystem
        for (const auto& subdir : DEFAULT_CONTENT_DIRECTORIES)
        {
            std::filesystem::path subdirPath = fs.JoinPath(contentDir, subdir);
            if (!fs.CreateDirectories(subdirPath))
            {
                VG_CORE_ERROR("ProjectSubsystem: Failed to create content subdirectory '{}'", subdir);
                return false;
            }
        }

        VG_CORE_INFO("ProjectSubsystem: Created {} content directories", DEFAULT_CONTENT_DIRECTORIES.size());
        return true;
    }

    bool ProjectSubsystem::WriteProjectFile(const std::filesystem::path& projectFilePath, const std::string& projectName)
    {
        std::ofstream file(projectFilePath);
        if (!file.is_open())
        {
            VG_CORE_ERROR("ProjectSubsystem: Failed to create project file: {}", projectFilePath.string());
            return false;
        }

        // Write simple project file format (can be extended to JSON/YAML later)
        file << "[Project]\n";
        file << "Name=" << projectName << "\n";
        file << "EngineVersion=1.0.0\n";
        file << "ContentDirectory=content\n";
        
        file.close();

        VG_CORE_INFO("ProjectSubsystem: Created project file: {}", projectFilePath.string());
        return true;
    }

    bool ProjectSubsystem::ReadProjectFile(const std::filesystem::path& projectFilePath, std::string& outProjectName)
    {
        std::ifstream file(projectFilePath);
        if (!file.is_open())
        {
            VG_CORE_ERROR("ProjectSubsystem: Failed to open project file: {}", projectFilePath.string());
            return false;
        }

        std::string line;
        bool foundProjectSection = false;
        bool foundName = false;

        while (std::getline(file, line))
        {
            // Trim whitespace
            size_t start = line.find_first_not_of(" \t\r\n");
            size_t end = line.find_last_not_of(" \t\r\n");
            if (start == std::string::npos)
                continue;
            
            line = line.substr(start, end - start + 1);

            // Check for section header
            if (line == "[Project]")
            {
                foundProjectSection = true;
                continue;
            }

            // Parse key=value pairs
            if (foundProjectSection)
            {
                size_t eqPos = line.find('=');
                if (eqPos != std::string::npos)
                {
                    std::string key = line.substr(0, eqPos);
                    std::string value = line.substr(eqPos + 1);

                    if (key == "Name")
                    {
                        outProjectName = value;
                        foundName = true;
                    }
                }
            }
        }

        file.close();

        if (!foundProjectSection)
        {
            VG_CORE_ERROR("ProjectSubsystem: Invalid project file format - missing [Project] section");
            return false;
        }

        if (!foundName || outProjectName.empty())
        {
            VG_CORE_ERROR("ProjectSubsystem: Invalid project file format - missing project name");
            return false;
        }

        VG_CORE_INFO("ProjectSubsystem: Read project file: {} (Name: {})", projectFilePath.string(), outProjectName);
        return true;
    }

    std::filesystem::path ProjectSubsystem::GetContentDirectory() const
    {
        if (m_ProjectPath.empty())
        {
            return {};
        }
        // Use FileSystem for path joining
        return platform::FileSystem::Get().JoinPath(m_ProjectPath, "content");
    }

    std::filesystem::path ProjectSubsystem::ResolveAssetPath(const std::string& relativePath) const
    {
        auto contentDir = GetContentDirectory();
        if (contentDir.empty())
        {
            VG_CORE_WARN("ProjectSubsystem: No project loaded, cannot resolve asset path: {}", relativePath);
            return {};
        }
        // Use FileSystem for path operations
        auto& fs = platform::FileSystem::Get();
        return fs.NormalizePath(fs.JoinPath(contentDir, relativePath));
    }

} // namespace Vanguard::core
