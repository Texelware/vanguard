#pragma once

#include "Vanguard/Core/Module.h"
#include "Vanguard/Core/UIPanel.h"
#include <imgui.h>

namespace Vanguard::editor
{
    /**
     * @brief Scene hierarchy panel for displaying and managing the scene graph.
     * 
     * This panel provides a tree view of all objects in the current scene,
     * allowing users to select, organize, and manage scene entities.
     */
    class SceneHierarchyPanel : public core::UIPanel
    {
    public:
        void OnRender() override
        {
            ImGui::Begin("Scene Hierarchy");
            ImGui::End();
        }

        const char* GetPanelName() const override { return "SceneHierarchy"; }
    };

    /**
     * @brief Properties inspector panel for editing selected object attributes.
     * 
     * Displays and allows modification of properties for the currently selected
     * entity, including transform, components, and custom attributes.
     */
    class PropertiesPanel : public core::UIPanel
    {
    public:
        void OnRender() override
        {
            ImGui::Begin("Properties");
            ImGui::End();
        }

        const char* GetPanelName() const override { return "Properties"; }
    };

    /**
     * @brief Asset browser panel for project asset management.
     * 
     * Provides browsing, importing, and management of project assets including
     * textures, models, materials, scripts, and other resources.
     */
    class AssetBrowserPanel : public core::UIPanel
    {
    public:
        void OnRender() override
        {
            ImGui::Begin("Asset Browser");
            ImGui::End();
        }

        const char* GetPanelName() const override { return "AssetBrowser"; }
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

    /**
     * @brief Main editor panel containing toolbar and status information.
     * 
     * Displays editor controls, playback buttons, and real-time performance
     * metrics such as frame rate.
     */
    class EditorPanel : public core::UIPanel
    {
    public:
        void OnRender() override
        {
            ImGui::Begin("Vanguard Editor");
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::End();
        }

        const char* GetPanelName() const override { return "EditorPanel"; }
    };

    /**
     * @brief Editor module responsible for editor UI initialization.
     * 
     * Manages the lifecycle of all editor panels and registers them with
     * the UISubsystem. Depends on Core and UI modules being loaded first.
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
            return { "Core", "UI" };
        }
    };

} // namespace Vanguard::editor
