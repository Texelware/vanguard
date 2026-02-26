#include "Vanguard/Editor/EditorModule.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/ModuleManager.h"
#include "Vanguard/Core/Log.h"
#include "Panels/AssetBrowserPanel.h"
#include "Panels/ViewportPanel.h"
#include "Panels/SceneHierarchyPanel.h"
#include "Panels/PropertiesPanel.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Subsystems/WorldSubsystem.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"

namespace Vanguard::editor
{

    void EditorModule::StartupModule()
    {
        VG_CORE_INFO("EditorModule: Starting up...");

        auto* subsystemManager = GetSubsystemManager();
        auto* uiSubsystem = subsystemManager->GetSubsystem<core::UISubsystem>();
        auto* projectSubsystem = subsystemManager->GetSubsystem<core::ProjectSubsystem>();
        auto* windowSubsystem = subsystemManager->GetSubsystem<core::WindowSubsystem>();
        auto* renderingSubsystem = subsystemManager->GetSubsystem<core::RenderingSubsystem>();
        auto* worldSubsystem = subsystemManager->GetSubsystem<core::WorldSubsystem>();
        auto* inputSubsystem = subsystemManager->GetSubsystem<core::InputSubsystem>();
        
        if (uiSubsystem)
        {
            // Register main menu bar first (renders at top)
            uiSubsystem->RegisterPanel(new MainMenuBarPanel(subsystemManager));
            
            // Register all editor UI panels with the UI subsystem
            auto* sceneHierarchyPanel = new SceneHierarchyPanel(worldSubsystem ? worldSubsystem->GetActiveScene() : nullptr);
            uiSubsystem->RegisterPanel(sceneHierarchyPanel);
            uiSubsystem->RegisterPanel(new PropertiesPanel(sceneHierarchyPanel, subsystemManager));
            uiSubsystem->RegisterPanel(new AssetBrowserPanel(subsystemManager));
            uiSubsystem->RegisterPanel(new ConsolePanel());
            
            // Register Viewport (must have RenderingSubsystem + InputSubsystem)
            if (renderingSubsystem && inputSubsystem)
            {
                auto* viewportPanel = new ViewportPanel(renderingSubsystem, uiSubsystem, inputSubsystem, worldSubsystem, sceneHierarchyPanel);
                uiSubsystem->RegisterPanel(viewportPanel);

                // Hook up camera update: UISubsystem ticks panels every frame during Tick().
                // We use a pre-render callback so the ViewProjection is set BEFORE the draw queue flushes.
                // RenderingSubsystem::BeginFrame → TickAll (UI panels render here + camera updates) → EndFrame (flush)
                // Store a raw pointer for the lambda to call OnUpdate each frame.
                m_ViewportPanel = viewportPanel;
            }
            else
            {
                VG_CORE_WARN("EditorModule: RenderingSubsystem or InputSubsystem not found! Viewport will not be available.");
            }
            
            VG_CORE_INFO("EditorModule: Registered all editor panels");
            
            // Subscribe to scene changes to update SceneHierarchyPanel
            if (worldSubsystem)
            {
                worldSubsystem->OnActiveSceneChanged.AddLambda([uiSubsystem](const Ref<core::Scene>& newScene) {
                    if (auto* panel = dynamic_cast<SceneHierarchyPanel*>(uiSubsystem->GetPanel("SceneHierarchy")))
                    {
                        panel->SetContext(newScene);
                    }
                });
            }
        }
        else
        {
            VG_CORE_ERROR("EditorModule: UISubsystem not found!");
        }

        // Subscribe to project changes for window title updates
        if (projectSubsystem)
        {
            // When project is opened
            projectSubsystem->OnProjectOpened.AddLambda([this](const std::string& projectName, const std::filesystem::path& projectPath) {
                UpdateWindowTitle(projectName);
            });
            
            // When project is created
            projectSubsystem->OnProjectCreated.AddLambda([this](const std::string& projectName, const std::filesystem::path& projectPath) {
                UpdateWindowTitle(projectName);
            });
            
            // When project path changes (including close)
            projectSubsystem->OnProjectPathChanged.AddLambda([this](const std::filesystem::path& newPath) {
                if (newPath.empty())
                {
                    UpdateWindowTitle("");
                }
            });
            
            VG_CORE_INFO("EditorModule: Subscribed to project events");
        }
        else
        {
            VG_CORE_WARN("EditorModule: ProjectSubsystem not found, window title updates disabled");
        }

        // Set initial window title
        UpdateWindowTitle("");
    }

    void EditorModule::ShutdownModule()
    {
        VG_CORE_INFO("EditorModule: Shutting down...");
    }

    void EditorModule::UpdateWindowTitle(const std::string& projectName)
    {
        auto* windowSubsystem = GetSubsystemManager()->GetSubsystem<core::WindowSubsystem>();
        if (!windowSubsystem)
        {
            return;
        }

        std::string title;
        if (projectName.empty())
        {
            title = "Vanguard Editor";
        }
        else
        {
            title = projectName + " - Vanguard Editor";
        }

        windowSubsystem->SetTitle(title);
        VG_CORE_INFO("EditorModule: Window title updated to '{}'", title);
    }

} // namespace Vanguard::editor

