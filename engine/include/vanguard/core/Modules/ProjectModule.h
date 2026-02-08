#pragma once

#include "Vanguard/Core/Module.h"

namespace Vanguard::core
{
    /**
     * @brief Project management module
     * 
     * Contains subsystems for managing project lifecycle:
     * - ProjectSubsystem: Manages current project path and settings
     * 
     * Depends on CoreModule to ensure the window and input are available
     */
    class ProjectModule : public Module
    {
    public:
        void StartupModule() override;
        void ShutdownModule() override;
        const char* GetModuleName() const override { return "Project"; }

        std::vector<std::string> GetDependencies() const override
        {
            return { DependsOn("Core") };
        }
    };

} // namespace Vanguard::core
