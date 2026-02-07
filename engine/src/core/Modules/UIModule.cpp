#include "Vanguard/Core/Modules/UIModule.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/ModuleManager.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{

    void UIModule::StartupModule()
    {
        VG_CORE_INFO("UIModule: Starting up...");

        auto* subsystemManager = GetSubsystemManager();
        if (subsystemManager)
        {
            subsystemManager->RegisterSubsystem<UISubsystem>();
            VG_CORE_INFO("UIModule: Registered UISubsystem");
        }
    }

    void UIModule::ShutdownModule()
    {
        VG_CORE_INFO("UIModule: Shutting down...");
    }

} // namespace Vanguard::core

// Auto-register UI module
using Vanguard::core::UIModule;
VANGUARD_REGISTER_MODULE(UIModule)
