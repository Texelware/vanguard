#include "Vanguard/Platform/FileSystem.h"
#include <mach-o/dyld.h>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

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

        /**
         * @brief macOS implementation of file picker dialog
         * Uses osascript (AppleScript) for native Cocoa file dialogs
         */
        std::vector<std::filesystem::path> OpenFileDialog(
            const std::string& title,
            const std::string& filters,
            bool allowMultiple) override
        {
            std::vector<std::filesystem::path> selectedFiles;
            
            // Build AppleScript command for file selection
            std::string script = "osascript -e 'tell application \"System Events\"' ";
            script += "-e 'activate' ";
            script += "-e 'set theFiles to choose file";
            
            if (allowMultiple)
            {
                script += " with multiple selections allowed";
            }
            
            script += " with prompt \"" + title + "\"' ";
            script += "-e 'set thePaths to \"\"' ";
            script += "-e 'repeat with aFile in theFiles' ";
            script += "-e 'set thePaths to thePaths & POSIX path of aFile & \"\\n\"' ";
            script += "-e 'end repeat' ";
            script += "-e 'return thePaths' ";
            script += "-e 'end tell'";
            
            // Execute osascript and capture output
            FILE* pipe = popen(script.c_str(), "r");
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
        static MacFileSystem instance;
        return instance;
    }

} // namespace Vanguard::platform
