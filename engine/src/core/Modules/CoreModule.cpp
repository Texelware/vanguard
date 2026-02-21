#include "Vanguard/Core/Modules/CoreModule.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Subsystems/AssetRegistrySubsystem.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Subsystems/WorldSubsystem.h"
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
            subsystemManager->RegisterSubsystem<RenderingSubsystem>();
            
            // AssetRegistrySubsystem is core functionality needed in both editor and shipped games
            // In editor: Works with ProjectSubsystem for project content scanning
            // In shipped games: Uses fallback content directory for runtime asset management
            subsystemManager->RegisterSubsystem<AssetRegistrySubsystem>();
            subsystemManager->RegisterSubsystem<AssetManagerSubsystem>();
            subsystemManager->RegisterSubsystem<WorldSubsystem>();
            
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
