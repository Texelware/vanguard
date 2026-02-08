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
    };



    FileSystem& FileSystem::Get()
    {
        static WindowsFileSystem instance;
        return instance;
    }

} // namespace Vanguard::platform

