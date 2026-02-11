#include "Vanguard/Platform/FileSystem.h"
#include <unistd.h>
#include <limits.h>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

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

        /**
         * @brief Linux implementation of file picker dialog
         * Uses zenity (GTK-based dialog tool) which is commonly available on Linux
         */
        std::vector<std::filesystem::path> OpenFileDialog(
            const std::string& title,
            const std::string& filters,
            bool allowMultiple) override
        {
            std::vector<std::filesystem::path> selectedFiles;
            
            // Build zenity command
            std::string command = "zenity --file-selection --title=\"" + title + "\"";
            
            if (allowMultiple)
            {
                command += " --multiple --separator=\n";
            }
            
            // Execute zenity and capture output
            FILE* pipe = popen(command.c_str(), "r");
            if (!pipe)
            {
                // Fallback: Try kdialog for KDE environments
                command = "kdialog --getopenfilename . \"" + title + "\"";
                if (allowMultiple)
                {
                    command = "kdialog --getopenfilename --multiple . \"" + title + "\"";
                }
                pipe = popen(command.c_str(), "r");
            }
            
            if (pipe)
            {
                char buffer[1024];
                std::string result;
                while (fgets(buffer, sizeof(buffer), pipe))
                {
                    result += buffer;
                }
                pclose(pipe);
                
                // Parse result - each file on a new line
                std::istringstream iss(result);
                std::string line;
                while (std::getline(iss, line))
                {
                    // Remove trailing whitespace
                    line.erase(line.find_last_not_of(" \n\r\t") + 1);
                    if (!line.empty())
                    {
                        selectedFiles.push_back(line);
                    }
                }
            }
            
            return selectedFiles;
        }
    };

    FileSystem& FileSystem::Get()
    {
        static LinuxFileSystem instance;
        return instance;
    }

} // namespace Vanguard::platform

