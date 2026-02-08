#include "Vanguard/Platform/FileSystem.h"
#include <unistd.h>
#include <limits.h>

namespace Vanguard::platform
{
    /**
     * @brief Linux-specific FileSystem implementation
     * 
     * Uses /proc/self/exe to determine executable path.
     * This implementation is only compiled on Linux platforms.
     */
    class LinuxFileSystem : public FileSystem
    {
    public:
        LinuxFileSystem() = default;
        ~LinuxFileSystem() override = default;

        /**
         * @brief Get the directory containing the executable (Linux implementation)
         * @return Absolute path to executable directory
         * 
         * Uses readlink on /proc/self/exe to get the executable path,
         * then extracts the parent directory.
         */
        std::filesystem::path GetExecutableDirectoryImpl() override {
            
            // Linux: Use readlink on /proc/self/exe to get executable path
            char buffer[PATH_MAX];
            ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
            
            if (len != -1)
            {
                buffer[len] = '\0';
                std::filesystem::path exePath(buffer);
                return exePath.parent_path();
            }

            // Fallback: return current working directory
            return std::filesystem::current_path();
            
        }
    };

    FileSystem& FileSystem::Get()
    {
        static LinuxFileSystem instance;
        return instance;
    }

} // namespace Vanguard::platform

