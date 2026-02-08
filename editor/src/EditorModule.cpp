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

        auto* uiSubsystem = GetSubsystemManager()->GetSubsystem<core::UISubsystem>();
        
        if (uiSubsystem)
        {
            // Register all editor UI panels with the UI subsystem
            uiSubsystem->RegisterPanel(new EditorPanel());
            uiSubsystem->RegisterPanel(new SceneHierarchyPanel());
            uiSubsystem->RegisterPanel(new PropertiesPanel());
            uiSubsystem->RegisterPanel(new AssetBrowserPanel());
            uiSubsystem->RegisterPanel(new ConsolePanel());
            
            VG_CORE_INFO("EditorModule: Registered all editor panels");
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

// Register module with the engine's module system
using Vanguard::editor::EditorModule;
VANGUARD_REGISTER_MODULE(EditorModule)
