#include "Vanguard/Platform/FileSystem.h"
#include <mach-o/dyld.h>

namespace Vanguard::platform
{
    /**
     * @brief macOS-specific FileSystem implementation
     * 
     * Uses _NSGetExecutablePath to determine executable path.
     * This implementation is only compiled on macOS platforms.
     */
    class MacFileSystem : public FileSystem
    {
    public:
        MacFileSystem() = default;
        ~MacFileSystem() override = default;

        /**
         * @brief Get the directory containing the executable (macOS implementation)
         * @return Absolute path to executable directory
         * 
         * Uses _NSGetExecutablePath from mach-o/dyld.h to get the executable path,
         * then extracts the parent directory.
         */
        std::filesystem::path GetExecutableDirectoryImpl() override {

             // macOS: Use _NSGetExecutablePath to get executable path
            char buffer[1024];
            uint32_t size = sizeof(buffer);
            
            if (_NSGetExecutablePath(buffer, &size) == 0)
            {
                std::filesystem::path exePath(buffer);
                return exePath.parent_path();
            }

            // Fallback: return current working directory
            return std::filesystem::current_path();

        }
    };

    FileSystem& FileSystem::Get()
    {
        static MacFileSystem instance;
        return instance;
    }

} // namespace Vanguard::platform
