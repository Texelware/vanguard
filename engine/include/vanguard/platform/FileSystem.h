#pragma once

#include <string>
#include <filesystem>
#include <memory>
#include <vector>

namespace Vanguard::platform
{
    /**
     * @brief Platform-agnostic FileSystem base class
     * 
     * Provides runtime path resolution based on executable location,
     * following industry-standard asset management patterns.
     * This ensures assets load correctly regardless of working directory.
     * 
     * Each platform (Windows, Linux, macOS) implements this class
     * with platform-specific system calls.
     * 
     * Example usage:
     *   std::filesystem::path fontPath = FileSystem::Get().GetAssetPath("fonts/Roboto.ttf");
     *   // Returns: "C:/MyGame/build/editor/Debug/assets/fonts/Roboto.ttf"
     */
    class FileSystem
    {
    public:
        virtual ~FileSystem() = default;

        /**
         * @brief Get the singleton instance (platform-specific)
         * @return Reference to the platform-specific FileSystem instance
         */
        static FileSystem& Get();

        /**
         * @brief Get the directory containing the executable
         * @return Absolute path to executable directory
         * Platform-specific implementation required.
         */
        virtual std::filesystem::path GetExecutableDirectoryImpl() = 0;

        // ===== Path Resolution =====

        /**
         * @brief Get the directory containing the executable
         * @return Absolute path to executable directory (e.g., "C:/Project/build/editor/Debug/")
         */
        std::filesystem::path GetExecutableDirectory();

        /**
         * @brief Get the directory for Engine/Editor internal assets (Icons, Fonts, Internal Shaders)
         * Defaults to: <executable_dir>/assets/
         */
        std::filesystem::path GetEngineAssetsDirectory();

        /**
         * @brief Get absolute path to an Engine/Editor asset
         * @param relativePath Relative path from engine assets directory (e.g., "fonts/Roboto.ttf")
         */
        std::filesystem::path GetEngineAssetPath(const std::string& relativePath);

        // ===== Project Path Management =====

        /**
         * @brief Set the current project path
         * Called by ProjectSubsystem when a project is loaded/changed
         * @param projectPath Absolute path to the project root directory
         */
        void SetProjectPath(const std::filesystem::path& projectPath);

        /**
         * @brief Get the current project path
         * @return Project root path, or empty if no project is set
         */
        std::filesystem::path GetProjectPath() const;

        /**
         * @brief Check if a project path is currently set
         */
        bool HasProjectPath() const;

        /**
         * @brief Get the directory for Game/Project assets (Textures, Models, Audio)
         * Returns: <project_path>/content/ if project is set, otherwise <executable_dir>/content/
         */
        std::filesystem::path GetProjectContentDirectory();

        /**
         * @brief Get absolute path to a Game/Project asset
         * @param relativePath Relative path from project content directory
         */
        std::filesystem::path GetProjectAssetPath(const std::string& relativePath);

        // ===== File Operations =====

        /**
         * @brief Check if a file exists
         * @param path Path to check
         * @return true if file exists and is a regular file
         */
        bool FileExists(const std::filesystem::path& path);

        /**
         * @brief Check if a path is a regular file
         * @param path Path to check
         * @return true if path exists and is a regular file
         */
        bool IsFile(const std::filesystem::path& path);

        // ===== Directory Operations =====

        /**
         * @brief Check if a directory exists
         * @param path Path to check
         * @return true if directory exists
         */
        bool DirectoryExists(const std::filesystem::path& path);

        /**
         * @brief Check if a path is a directory
         * @param path Path to check
         * @return true if path exists and is a directory
         */
        bool IsDirectory(const std::filesystem::path& path);

        /**
         * @brief Create a single directory
         * @param path Path to the directory to create
         * @return true if directory was created or already exists
         */
        bool CreateDirectory(const std::filesystem::path& path);

        /**
         * @brief Create a directory and all parent directories if needed
         * @param path Path to the directory to create
         * @return true if directories were created or already exist
         */
        bool CreateDirectories(const std::filesystem::path& path);

        /**
         * @brief Create a new folder with auto-generated name (e.g., "NewFolder", "NewFolder1", etc.)
         * @param parentPath Parent directory where the folder should be created
         * @param baseName Base name for the folder (default: "NewFolder")
         * @return Path to the created folder, or empty path on failure
         */
        std::filesystem::path CreateFolder(const std::filesystem::path& parentPath, const std::string& baseName = "NewFolder");

        /**
         * @brief Remove a file or directory (recursively for directories)
         * @param path Path to remove
         * @return true if removed successfully
         */
        bool RemoveAll(const std::filesystem::path& path);

        /**
         * @brief Rename/move a file or directory
         * @param oldPath Current path
         * @param newPath New path
         * @return true if renamed successfully, false on error
         */
        bool RenameFile(const std::filesystem::path& oldPath, const std::filesystem::path& newPath);

        /**
         * @brief Get all files in a directory with a specific extension
         * @param directory Directory to search in (non-recursive)
         * @param extension File extension to filter by (e.g., ".vanguard" or "vanguard")
         * @return Vector of file paths matching the extension
         */
        std::vector<std::filesystem::path> GetFilesWithExtension(const std::filesystem::path& directory, const std::string& extension);

        // ===== Path Utilities =====

        /**
         * @brief Get the absolute path for a given path
         * @param path Path to convert
         * @return Absolute path
         */
        std::filesystem::path GetAbsolutePath(const std::filesystem::path& path);

        /**
         * @brief Normalize a path (resolve . and .. and use consistent separators)
         * @param path Path to normalize
         * @return Normalized path
         */
        std::filesystem::path NormalizePath(const std::filesystem::path& path);

        /**
         * @brief Join two paths together
         * @param base Base path
         * @param relative Relative path to append
         * @return Combined path
         */
        std::filesystem::path JoinPath(const std::filesystem::path& base, const std::string& relative);

        /**
         * @brief Get the parent directory of a path
         * @param path Path to get parent of
         * @return Parent directory path
         */
        std::filesystem::path GetParentPath(const std::filesystem::path& path);

        /**
         * @brief Get the file extension
         * @param path Path to get extension from
         * @return Extension including the dot (e.g., ".txt")
         */
        std::string GetExtension(const std::filesystem::path& path);

        // ===== Platform Dialogs =====

        /**
         * @brief Open a native file picker dialog to select files
         * Platform-specific implementation required.
         * @param title Dialog window title
         * @param filters File type filters (e.g., "Image Files (*.png;*.jpg)\0*.png;*.jpg\0")
         * @param allowMultiple Allow selecting multiple files
         * @return Vector of selected file paths (empty if cancelled)
         */
        virtual std::vector<std::filesystem::path> OpenFileDialog(
            const std::string& title = "Select Files",
            const std::string& filters = "",
            bool allowMultiple = true) = 0;

    protected:
        // Cache the executable directory to avoid repeated system calls
        std::filesystem::path m_ExecutableDirectory;
        // Current project path (set by ProjectSubsystem)
        std::filesystem::path m_ProjectPath;
        bool m_Initialized = false;

        void Initialize();
    };

} // namespace Vanguard::platform

