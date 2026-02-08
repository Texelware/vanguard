#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Delegate.h"
#include <filesystem>
#include <string>
#include <vector>

// Delegate for project lifecycle events
VANGUARD_DECLARE_MULTICAST_DELEGATE_OneParam(FOnProjectPathChanged, const std::filesystem::path&);
VANGUARD_DECLARE_MULTICAST_DELEGATE_TwoParams(FOnProjectCreated, const std::string&, const std::filesystem::path&);
VANGUARD_DECLARE_MULTICAST_DELEGATE_TwoParams(FOnProjectOpened, const std::string&, const std::filesystem::path&);

namespace Vanguard::core
{
    /**
     * @brief Project subsystem manages current project state
     * 
     * Responsible for:
     * - Creating new projects with proper directory structure
     * - Opening existing projects from .vanguard files
     * - Tracking the current project path
     * - Notifying systems when project changes
     * - Providing project-relative path resolution
     * 
     * Project Structure (similar to Unreal Engine):
     *   ProjectRoot/
     *   ├── ProjectName.vanguard    (project file)
     *   └── content/
     *       ├── textures/
     *       ├── models/
     *       ├── scripts/
     *       ├── materials/
     *       ├── audio/
     *       ├── levels/
     *       ├── blueprints/
     *       └── ui/
     * 
     * Usage:
     *   auto& projectSubsystem = SubsystemManager::Get().GetSubsystem<ProjectSubsystem>();
     *   projectSubsystem.CreateProject("MyGame", "C:/Projects");
     *   // or
     *   projectSubsystem.OpenProject("C:/Projects/MyGame/MyGame.vanguard");
     */
    class ProjectSubsystem : public Subsystem
    {
    public:
        // Project file extension (without dot)
        static constexpr const char* PROJECT_FILE_EXTENSION = "vanguard";
        
        // Default content subdirectories created for new projects
        static inline const std::vector<std::string> DEFAULT_CONTENT_DIRECTORIES = {
            "textures",
            "models",
            "scripts",
            "materials",
            "audio",
            "levels",
            "blueprints",
            "ui",
            "particles",
            "animations"
        };

        ProjectSubsystem() = default;
        ~ProjectSubsystem() override = default;

        // Subsystem interface
        void Initialize() override;
        void Shutdown() override;
        int32_t GetTickPriority() const override { return 50; } // Early priority - project info needed by other systems
        const char* GetSubsystemName() const override { return "ProjectSubsystem"; }

        // ===== Project Creation & Opening =====

        /**
         * @brief Create a new project with the standard directory structure
         * 
         * Creates the following structure:
         *   parentDirectory/
         *   └── projectName/
         *       ├── projectName.vanguard
         *       └── content/
         *           ├── textures/
         *           ├── models/
         *           ├── scripts/
         *           └── ... (other default directories)
         * 
         * @param projectName Name of the project (also used for directory and .vanguard file)
         * @param parentDirectory Directory where the project folder will be created
         * @return true if project was created successfully
         */
        bool CreateProject(const std::string& projectName, const std::filesystem::path& parentDirectory);

        /**
         * @brief Open an existing project from a .vanguard file
         * @param projectFilePath Path to the .vanguard project file
         * @return true if project was opened successfully
         */
        bool OpenProject(const std::filesystem::path& projectFilePath);

        /**
         * @brief Close the current project
         */
        void CloseProject();

        // ===== Project Information =====

        /**
         * @brief Get the current project name
         * @return Project name, or empty string if no project loaded
         */
        const std::string& GetProjectName() const { return m_ProjectName; }

        /**
         * @brief Get the path to the .vanguard project file
         * @return Path to project file, or empty if no project loaded
         */
        const std::filesystem::path& GetProjectFilePath() const { return m_ProjectFilePath; }

        /**
         * @brief Get the current project root directory
         * @return Absolute path to project root, or empty path if no project loaded
         */
        const std::filesystem::path& GetProjectPath() const { return m_ProjectPath; }

        /**
         * @brief Check if a project is currently loaded
         */
        bool HasProjectLoaded() const { return !m_ProjectPath.empty(); }

        /**
         * @brief Get the project's content directory
         * @return Path to project content folder (e.g., "C:/Projects/MyGame/content")
         */
        std::filesystem::path GetContentDirectory() const;

        /**
         * @brief Resolve a relative asset path to absolute
         * @param relativePath Path relative to project content directory
         * @return Absolute path to the asset
         */
        std::filesystem::path ResolveAssetPath(const std::string& relativePath) const;

        // ===== Delegates =====
        
        /**
         * @brief Called when project path changes
         * Params: new project path
         */
        FOnProjectPathChanged OnProjectPathChanged;

        /**
         * @brief Called when a new project is created
         * Params: project name, project path
         */
        FOnProjectCreated OnProjectCreated;

        /**
         * @brief Called when a project is opened
         * Params: project name, project path  
         */
        FOnProjectOpened OnProjectOpened;

    private:
        std::string m_ProjectName;
        std::filesystem::path m_ProjectPath;
        std::filesystem::path m_ProjectFilePath;

        /**
         * @brief Internal: Set the project path and update FileSystem
         */
        bool SetProjectPath(const std::filesystem::path& projectPath);

        /**
         * @brief Internal: Create the default content directory structure
         */
        bool CreateContentDirectories(const std::filesystem::path& contentDir);

        /**
         * @brief Internal: Write the .vanguard project file
         */
        bool WriteProjectFile(const std::filesystem::path& projectFilePath, const std::string& projectName);

        /**
         * @brief Internal: Read and validate a .vanguard project file
         */
        bool ReadProjectFile(const std::filesystem::path& projectFilePath, std::string& outProjectName);
    };

} // namespace Vanguard::core
