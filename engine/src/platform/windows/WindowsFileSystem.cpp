#include "Vanguard/Platform/FileSystem.h"
#include <Windows.h>

namespace Vanguard::platform
{
    /**
     * @brief Windows-specific FileSystem implementation
     * 
     * Uses Windows API (GetModuleFileName) to determine executable path.
     * This implementation is only compiled on Windows platforms.
     */
    class WindowsFileSystem : public FileSystem
    {
    public:
        WindowsFileSystem() = default;
        ~WindowsFileSystem() override = default;

            /**
             * @brief Get the directory containing the executable (Windows implementation)
             * @return Absolute path to executable directory
             * 
             * Uses GetModuleFileNameA from Windows API to get the executable path,
             * then extracts the parent directory.
             */
            std::filesystem::path GetExecutableDirectoryImpl() override {
                // Windows: Use GetModuleFileName to get executable path
            char buffer[MAX_PATH];
            GetModuleFileNameA(NULL, buffer, MAX_PATH);
            
            std::filesystem::path exePath(buffer);
            return exePath.parent_path();
        }

        /**
         * @brief Windows implementation of file picker dialog
         * Uses Win32 OPENFILENAME API
         */
        std::vector<std::filesystem::path> OpenFileDialog(
            const std::string& title,
            const std::string& filters,
            bool allowMultiple) override
        {
            std::vector<std::filesystem::path> selectedFiles;
            
            // Buffer for file paths (supports multiple files)
            const DWORD bufferSize = 65536; // 64KB buffer for multiple file selection
            char fileBuffer[bufferSize] = {};
            
            OPENFILENAMEA ofn = {};
            ofn.lStructSize = sizeof(OPENFILENAMEA);
            ofn.hwndOwner = NULL; // TODO: Could pass window handle here
            ofn.lpstrFile = fileBuffer;
            ofn.nMaxFile = bufferSize;
            ofn.lpstrTitle = title.c_str();
            ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            
            if (allowMultiple)
            {
                ofn.Flags |= OFN_ALLOWMULTISELECT;
            }
            
            // Set filters if provided (format: "Name\0Pattern\0Name\0Pattern\0\0")
            if (!filters.empty())
            {
                ofn.lpstrFilter = filters.c_str();
            }
            else
            {
                // Default: All files
                ofn.lpstrFilter = "All Files (*.*)\0*.*\0";
            }
            
            // Show the dialog
            if (GetOpenFileNameA(&ofn))
            {
                // Parse the result
                // If multiple files: "Directory\0File1\0File2\0File3\0\0"
                // If single file: "FullPath\0"
                
                std::string directory(fileBuffer);
                const char* ptr = fileBuffer + directory.size() + 1;
                
                // Check if multiple files were selected
                if (*ptr != '\0')
                {
                    // Multiple files: directory is in fileBuffer, files follow
                    std::filesystem::path dirPath(directory);
                    while (*ptr)
                    {
                        std::string filename(ptr);
                        selectedFiles.push_back(dirPath / filename);
                        ptr += filename.size() + 1;
                    }
                }
                else
                {
                    // Single file: directory is actually the full path
                    selectedFiles.push_back(directory);
                }
            }
            
            return selectedFiles;
        }
    };



    FileSystem& FileSystem::Get()
    {
        static WindowsFileSystem instance;
        return instance;
    }

} // namespace Vanguard::platform

