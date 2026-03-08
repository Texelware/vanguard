#pragma once

#include "Vanguard/Core/Module.h"
#include "Vanguard/Core/UIPanel.h"
#include "Vanguard/Core/Subsystems/ProjectSubsystem.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Subsystems/WorldSubsystem.h"
#include "Vanguard/Core/SceneSerializer.h"
#include "Vanguard/Core/Entity.h"
#include <imgui.h>
#include <cstring>
#include <glm/glm.hpp>
#include <glm/trigonometric.hpp>

// Forward declare for native file dialogs
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#endif

namespace Vanguard::editor
{
    /**
     * @brief Main menu bar panel with File, Edit, View menus.
     * 
     * Provides access to project operations (New, Open, Close) and other
     * editor-wide commands. This is the primary navigation interface.
     */
    class MainMenuBarPanel : public core::UIPanel
    {
    public:
        MainMenuBarPanel(core::SubsystemManager* subsystemManager)
            : m_SubsystemManager(subsystemManager)
        {
        }

        void OnRender() override
        {
            if (ImGui::BeginMainMenuBar())
            {
                RenderFileMenu();
                RenderEditMenu();
                RenderViewMenu();
                RenderHelpMenu();
                
                ImGui::EndMainMenuBar();
            }
            
            // Render dialogs
            RenderNewProjectDialog();
        }

        const char* GetPanelName() const override { return "MainMenuBar"; }

    private:
        void RenderFileMenu()
        {
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("New Project...", "Ctrl+Shift+N"))
                {
                    m_ShowNewProjectDialog = true;
                }
                
                if (ImGui::MenuItem("Open Project...", "Ctrl+Shift+O"))
                {
                    OpenProjectDialog();
                }
                
                ImGui::Separator();
                
                auto* projectSubsystem = m_SubsystemManager->GetSubsystem<core::ProjectSubsystem>();
                bool hasProject = projectSubsystem && projectSubsystem->HasProjectLoaded();

                if (ImGui::MenuItem("New Scene", "Ctrl+N", false, hasProject))
                {
                    NewScene();
                }

                if (ImGui::MenuItem("Open Scene...", "Ctrl+O", false, hasProject))
                {
                    OpenSceneDialog();
                }

                if (ImGui::MenuItem("Save Scene", "Ctrl+S", false, hasProject))
                {
                    SaveScene();
                }

                if (ImGui::MenuItem("Save Scene As...", "Ctrl+Shift+S", false, hasProject))
                {
                    SaveSceneAsDialog();
                }
                
                ImGui::Separator();
                
                // Only show when project is loaded
                if (ImGui::MenuItem("Close Project", nullptr, false, hasProject))
                {
                    if (projectSubsystem)
                    {
                        projectSubsystem->CloseProject();
                    }
                    m_CurrentScenePath.clear();
                }
                
                ImGui::Separator();
                
                if (ImGui::MenuItem("Exit", "Alt+F4"))
                {
                    // TODO: Trigger application close
                }
                
                ImGui::EndMenu();
            }
        }

        void RenderEditMenu()
        {
            if (ImGui::BeginMenu("Edit"))
            {
                if (ImGui::MenuItem("Undo", "Ctrl+Z", false, false)) {}
                if (ImGui::MenuItem("Redo", "Ctrl+Y", false, false)) {}
                ImGui::Separator();
                if (ImGui::MenuItem("Cut", "Ctrl+X", false, false)) {}
                if (ImGui::MenuItem("Copy", "Ctrl+C", false, false)) {}
                if (ImGui::MenuItem("Paste", "Ctrl+V", false, false)) {}
                ImGui::Separator();
                if (ImGui::MenuItem("Project Settings...", nullptr, false, false)) {}
                if (ImGui::MenuItem("Editor Preferences...", nullptr, false, false)) {}
                
                ImGui::EndMenu();
            }
        }

        void RenderViewMenu()
        {
            if (ImGui::BeginMenu("View"))
            {
                auto* uiSubsystem = m_SubsystemManager->GetSubsystem<core::UISubsystem>();
                
                if (uiSubsystem)
                {
                    // Helper lambda to create a toggleable menu item for a panel
                    auto RenderPanelMenuItem = [uiSubsystem](const char* label, const char* panelName)
                    {
                        core::UIPanel* panel = uiSubsystem->GetPanel(panelName);
                        if (panel)
                        {
                            bool isVisible = panel->IsVisible();
                            if (ImGui::MenuItem(label, nullptr, isVisible))
                            {
                                panel->SetVisible(!isVisible);
                            }
                        }
                        else
                        {
                            // Panel not registered yet, show as disabled
                            ImGui::MenuItem(label, nullptr, false, false);
                        }
                    };

                    // Panel visibility toggles
                    RenderPanelMenuItem("Scene Hierarchy", "SceneHierarchy");
                    RenderPanelMenuItem("Properties", "Properties");
                    RenderPanelMenuItem("Asset Browser", "AssetBrowser");
                    RenderPanelMenuItem("Console", "Console");
                    
                    ImGui::Separator();
                    
                    if (ImGui::MenuItem("Show All Panels"))
                    {
                        for (const auto& panel : uiSubsystem->GetPanels())
                        {
                            panel->SetVisible(true);
                        }
                    }
                    
                    if (ImGui::MenuItem("Hide All Panels"))
                    {
                        for (const auto& panel : uiSubsystem->GetPanels())
                        {
                            // Don't hide the menu bar
                            if (strcmp(panel->GetPanelName(), "MainMenuBar") != 0)
                            {
                                panel->SetVisible(false);
                            }
                        }
                    }
                }
                else
                {
                    ImGui::MenuItem("(UI System not available)", nullptr, false, false);
                }
                
                ImGui::EndMenu();
            }
        }

        void RenderHelpMenu()
        {
            if (ImGui::BeginMenu("Help"))
            {
                if (ImGui::MenuItem("Documentation")) {}
                if (ImGui::MenuItem("About Vanguard")) {}
                
                ImGui::EndMenu();
            }
        }

        void RenderNewProjectDialog()
        {
            if (!m_ShowNewProjectDialog)
                return;

            ImGui::OpenPopup("New Project");
            
            // Center the popup
            ImVec2 center = ImGui::GetMainViewport()->GetCenter();
            ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(500, 200), ImGuiCond_Appearing);

            if (ImGui::BeginPopupModal("New Project", &m_ShowNewProjectDialog, ImGuiWindowFlags_AlwaysAutoResize))
            {
                ImGui::Text("Create a new Vanguard project");
                ImGui::Separator();
                
                ImGui::InputText("Project Name", m_NewProjectName, sizeof(m_NewProjectName));
                
                ImGui::InputText("Location", m_NewProjectLocation, sizeof(m_NewProjectLocation));
                ImGui::SameLine();
                if (ImGui::Button("Browse..."))
                {
                    std::string path = BrowseForFolder();
                    if (!path.empty())
                    {
                        strncpy_s(m_NewProjectLocation, path.c_str(), sizeof(m_NewProjectLocation) - 1);
                    }
                }

                ImGui::Separator();

                // Validation
                bool canCreate = strlen(m_NewProjectName) > 0 && strlen(m_NewProjectLocation) > 0;
                
                if (!canCreate)
                {
                    ImGui::BeginDisabled();
                }
                
                if (ImGui::Button("Create", ImVec2(120, 0)))
                {
                    auto* projectSubsystem = m_SubsystemManager->GetSubsystem<core::ProjectSubsystem>();
                    if (projectSubsystem)
                    {
                        if (projectSubsystem->CreateProject(m_NewProjectName, m_NewProjectLocation))
                        {
                            m_ShowNewProjectDialog = false;
                            // Clear for next time
                            memset(m_NewProjectName, 0, sizeof(m_NewProjectName));
                        }
                    }
                }
                
                if (!canCreate)
                {
                    ImGui::EndDisabled();
                }
                
                ImGui::SameLine();
                
                if (ImGui::Button("Cancel", ImVec2(120, 0)))
                {
                    m_ShowNewProjectDialog = false;
                }
                
                ImGui::EndPopup();
            }
        }

        void OpenProjectDialog()
        {
#ifdef _WIN32
            OPENFILENAMEA ofn;
            char szFile[MAX_PATH] = "";
            
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = NULL;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = "Vanguard Project\0*.vanguard\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.lpstrTitle = "Open Vanguard Project";
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
            
            if (GetOpenFileNameA(&ofn))
            {
                auto* projectSubsystem = m_SubsystemManager->GetSubsystem<core::ProjectSubsystem>();
                if (projectSubsystem)
                {
                    projectSubsystem->OpenProject(szFile);
                }
                m_CurrentScenePath.clear();
            }
#else
            VG_CORE_WARN("File dialogs not implemented for this platform");
#endif
        }

        void NewScene()
        {
            auto* worldSubsystem = m_SubsystemManager->GetSubsystem<core::WorldSubsystem>();
            if (worldSubsystem)
            {
                // Just recreate a new scene, set it active
                auto newScene = std::make_shared<core::Scene>();
                worldSubsystem->SetActiveScene(newScene);

                // Add a default Directional Light so the scene isn't dark out of the box.
                // The user can see, modify, or delete it from the Scene Hierarchy.
                core::Entity defaultLight = newScene->CreateEntity("Directional Light");
                auto& tc = defaultLight.GetComponent<core::TransformComponent>();
                tc.Rotation = glm::vec3(glm::radians(-50.0f), glm::radians(-30.0f), 0.0f);
                defaultLight.AddComponent<core::DirectionalLightComponent>();

                m_CurrentScenePath.clear();
                VG_CORE_INFO("Created new scene with default Directional Light");
            }
        }

        void OpenSceneDialog()
        {
#ifdef _WIN32
            OPENFILENAMEA ofn;
            char szFile[MAX_PATH] = "";
            
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = NULL;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = "Vanguard Scene\0*.vscene\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrTitle = "Open Vanguard Scene";
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
            
            auto* projectSubsystem = m_SubsystemManager->GetSubsystem<core::ProjectSubsystem>();
            if (projectSubsystem && projectSubsystem->HasProjectLoaded())
            {
                ofn.lpstrInitialDir = projectSubsystem->GetContentDirectory().string().c_str();
            }

            if (GetOpenFileNameA(&ofn))
            {
                auto* worldSubsystem = m_SubsystemManager->GetSubsystem<core::WorldSubsystem>();
                if (worldSubsystem)
                {
                    auto newScene = std::make_shared<core::Scene>();
                    core::SceneSerializer serializer(newScene, m_SubsystemManager);
                    if (serializer.Deserialize(szFile))
                    {
                        worldSubsystem->SetActiveScene(newScene);
                        m_CurrentScenePath = szFile;
                        VG_CORE_INFO("Successfully loaded scene: {}", szFile);
                    }
                    else
                    {
                        VG_CORE_ERROR("Failed to load scene: {}", szFile);
                    }
                }
            }
#endif
        }

        void SaveScene()
        {
            if (m_CurrentScenePath.empty())
            {
                SaveSceneAsDialog();
            }
            else
            {
                auto* worldSubsystem = m_SubsystemManager->GetSubsystem<core::WorldSubsystem>();
                if (worldSubsystem && worldSubsystem->GetActiveScene())
                {
                    core::SceneSerializer serializer(worldSubsystem->GetActiveScene(), m_SubsystemManager);
                    serializer.Serialize(m_CurrentScenePath);
                    VG_CORE_INFO("Saved scene to: {}", m_CurrentScenePath);
                }
            }
        }

        void SaveSceneAsDialog()
        {
#ifdef _WIN32
            OPENFILENAMEA ofn;
            char szFile[MAX_PATH] = "";
            
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = NULL;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = "Vanguard Scene\0*.vscene\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrDefExt = "vscene";
            ofn.lpstrTitle = "Save Vanguard Scene As";
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
            
            auto* projectSubsystem = m_SubsystemManager->GetSubsystem<core::ProjectSubsystem>();
            if (projectSubsystem && projectSubsystem->HasProjectLoaded())
            {
                ofn.lpstrInitialDir = projectSubsystem->GetContentDirectory().string().c_str();
            }

            if (GetSaveFileNameA(&ofn))
            {
                m_CurrentScenePath = szFile;
                SaveScene();
            }
#endif
        }

        std::string BrowseForFolder()
        {
#ifdef _WIN32
            BROWSEINFOA bi = { 0 };
            bi.lpszTitle = "Select Project Location";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            
            LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
            if (pidl != nullptr)
            {
                char path[MAX_PATH];
                if (SHGetPathFromIDListA(pidl, path))
                {
                    CoTaskMemFree(pidl);
                    return std::string(path);
                }
                CoTaskMemFree(pidl);
            }
#endif
            return "";
        }

    private:
        core::SubsystemManager* m_SubsystemManager = nullptr;
        bool m_ShowNewProjectDialog = false;
        char m_NewProjectName[256] = "";
        char m_NewProjectLocation[512] = "";
        std::string m_CurrentScenePath;
    };

    



    /**
     * @brief Console panel for displaying engine and application logs.
     * 
     * Provides real-time log output with filtering capabilities for info,
     * warning, and error messages from the engine and running application.
     */
    class ConsolePanel : public core::UIPanel
    {
    public:
        void OnRender() override
        {
            ImGui::Begin("Console");
            ImGui::End();
        }

        const char* GetPanelName() const override { return "Console"; }
    };

    class ViewportPanel; // Forward declaration

    /**
     * @brief Editor module responsible for editor UI initialization.
     * 
     * Manages the lifecycle of all editor panels and registers them with
     * the UISubsystem. Depends on Core, Project, and UI modules being loaded first.
     */
    class EditorModule : public core::Module
    {
    public:
        void StartupModule() override;
        void ShutdownModule() override;
        const char* GetModuleName() const override { return "Editor"; }
        
        /**
         * @brief Declares module dependencies.
         * @return Vector of module names that must be loaded before this module.
         */
        std::vector<std::string> GetDependencies() const override
        {
            return { "Core", "Project", "UI" };
        }
        
    private:
        /**
         * @brief Update window title based on project state
         */
        void UpdateWindowTitle(const std::string& projectName = "");

        ViewportPanel* m_ViewportPanel = nullptr;
    };

} // namespace Vanguard::editor
