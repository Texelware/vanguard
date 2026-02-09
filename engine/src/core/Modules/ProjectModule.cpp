#include "Vanguard/Core/Modules/ProjectModule.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{

    void ProjectModule::StartupModule()
    {
        VG_CORE_INFO("ProjectModule: Starting up...");

        auto* subsystemManager = GetSubsystemManager();
        if (subsystemManager)
        {
            // ProjectSubsystem is editor-only (manages .vanguard project files)
            subsystemManager->RegisterSubsystem<ProjectSubsystem>();
            
            VG_CORE_INFO("ProjectModule: Registered ProjectSubsystem");
        }
        else
        {
            VG_CORE_ERROR("ProjectModule: SubsystemManager not available!");
        }
    }

    void ProjectModule::ShutdownModule()
    {
        VG_CORE_INFO("ProjectModule: Shutting down...");
    }

} // namespace Vanguard::core

