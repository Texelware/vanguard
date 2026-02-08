#pragma once

#include <string>
#include <filesystem>
#include <memory>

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

        /**
         * @brief Get the directory for Game/Projecct assets (Textures, Models, Audio)
         * Defaults to: <executable_dir>/content/
         */
        std::filesystem::path GetProjectContentDirectory();

        /**
         * @brief Get absolute path to a Game/Project asset
         * @param relativePath Relative path from project content directory
         */
        std::filesystem::path GetProjectAssetPath(const std::string& relativePath);

        /**
         * @brief Check if a file exists
         * @param path Path to check (can be relative or absolute)
         * @return true if file exists
         */
        bool FileExists(const std::filesystem::path& path);

    protected:
        // Cache the executable directory to avoid repeated system calls
        std::filesystem::path m_ExecutableDirectory;
        bool m_Initialized = false;

        void Initialize();
    };

} // namespace Vanguard::Platform
