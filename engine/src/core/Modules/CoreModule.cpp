#include "Vanguard/Core/Modules/CoreModule.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/ModuleManager.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{

    void CoreModule::StartupModule()
    {
        VG_CORE_INFO("CoreModule: Starting up...");

        // Register core subsystems
        auto* subsystemManager = GetSubsystemManager();
        if (subsystemManager)
        {
            subsystemManager->RegisterSubsystem<WindowSubsystem>();
            subsystemManager->RegisterSubsystem<InputSubsystem>();
            
            VG_CORE_INFO("CoreModule: Registered core subsystems");
        }
        else
        {
            VG_CORE_ERROR("CoreModule: SubsystemManager not available!");
        }
    }

    void CoreModule::ShutdownModule()
    {
        VG_CORE_INFO("CoreModule: Shutting down...");
        // Subsystems are automatically shutdown by SubsystemManager
    }

} // namespace Vanguard::core
