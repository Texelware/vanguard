#pragma once

#include "Vanguard/Core/Module.h"
#include "Vanguard/Core/UIPanel.h"
#include <imgui.h>

namespace Vanguard::editor
{
    /**
     * @brief Main editor panel containing the UI
     */
    class EditorPanel : public core::UIPanel
    {
    public:
        void OnRender() override
        {
            ImGui::Begin("Vanguard Editor");
            ImGui::Text("Welcome to Vanguard Engine!");
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::Separator();
            ImGui::Text("Modules Loaded: %d", 1); // Mock data for now
            ImGui::End();

            ImGui::ShowDemoWindow();
        }

        const char* GetPanelName() const override { return "EditorPanel"; }
    };

    /**
     * @brief Editor module
     * Registers editor panels with the UISubsystem
     */
    class EditorModule : public core::Module
    {
    public:
        void StartupModule() override;
        void ShutdownModule() override;
        const char* GetModuleName() const override { return "Editor"; }
        
        // Editor depends on Core and UI modules
        std::vector<std::string> GetDependencies() const override
        {
            return { "Core", "UI" };
        }
    };

} // namespace Vanguard::editor
