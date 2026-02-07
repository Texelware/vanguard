#include "Vanguard/Editor/EditorModule.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/ModuleManager.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::editor
{

    void EditorModule::StartupModule()
    {
        VG_CORE_INFO("EditorModule: Starting up...");

        // Get UI Subsystem
        auto* uiSubsystem = GetSubsystemManager()->GetSubsystem<core::UISubsystem>();
        
        if (uiSubsystem)
        {
            // Register editor panel
            uiSubsystem->RegisterPanel(new EditorPanel());
            VG_CORE_INFO("EditorModule: Registered EditorPanel");
        }
        else
        {
            VG_CORE_ERROR("EditorModule: UISubsystem not found!");
        }
    }

    void EditorModule::ShutdownModule()
    {
        VG_CORE_INFO("EditorModule: Shutting down...");
    }

} // namespace Vanguard::editor

// Auto-register editor module
using Vanguard::editor::EditorModule;
VANGUARD_REGISTER_MODULE(EditorModule)
