#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/UIPanel.h"
#include <vector>

#include <typeindex>
#include <string>
#include <imgui.h>
#include <nvrhi/nvrhi.h>

namespace Vanguard::core
{
    class WindowSubsystem;
    class RenderingSubsystem;
    class ImGuiBackend;
}

namespace Vanguard::platform
{
    class GraphicsContext;
}

namespace Vanguard::core
{

    /**
     * @brief The main UI System
     * 
     * Handles rendering of all UI panels.
     * Abstraction over the underlying UI Renderer (currently Dear ImGui).
     */
    class UISubsystem : public Subsystem
    {
    public:
        UISubsystem();
        ~UISubsystem() override; // Defined in .cpp due to GraphicsContext forward declaration

        // Subsystem Lifecycle
        void Initialize() override;
        void Shutdown() override;
        // Tick only runs BeginUI + RenderPanels (records ImGui commands)
        // SubmitUI() must be called AFTER 3D rendering to flush ImGui to GPU
        void Tick(float DeltaTime) override;
        int32_t GetTickPriority() const override { return 900; } // Render UI last
        const char* GetSubsystemName() const override { return "UISubsystem"; }
        std::vector<std::type_index> GetDependencies() const override;

        /**
         * @brief Submit ImGui draw data to the GPU.
         * MUST be called AFTER RenderingSubsystem::EndFrame so the scene
         * texture is fully rendered before ImGui samples it.
         */
        void SubmitUI();

        /**
         * @brief Register a generic UI panel
         */
        void RegisterPanel(UIPanel* panel);

        /**
         * @brief Unregister a panel
         */
        void UnregisterPanel(UIPanel* panel);

        /**
         * @brief Get a panel by name
         * @param name The panel name (from GetPanelName())
         * @return Pointer to the panel, or nullptr if not found
         */
        UIPanel* GetPanel(const char* name);
        
        /**
         * @brief Register an engine texture with the UI system for display in ImGui
         */
        ImTextureID RegisterTexture(void* textureHandle); // Using void* to avoid NVRHI dependency in header? No, we include nvrhi in simple way or just forward declare. Wait, nvrhi::TextureHandle is a Ref wrapper.

        // It is better to use a dedicated handle type or just include nvrhi. UI Subsystem already includes Base.h which might not include nvrhi.
        // Let's forward declare nvrhi types.
        ImTextureID RegisterTexture(nvrhi::TextureHandle texture);

        /**
         * @brief Get all registered panels
         * @return Reference to the panels vector
         */
        const std::vector<Ref<UIPanel>>& GetPanels() const { return m_Panels; }

    private:
        WindowSubsystem* m_WindowSubsystem = nullptr;
        RenderingSubsystem* m_RenderingSubsystem = nullptr;
        
        // Use pointer instead of Scope, as RenderingSubsystem owns it
        platform::GraphicsContext* m_GraphicsContext = nullptr;
        std::unique_ptr<ImGuiBackend> m_Backend;

        std::vector<Ref<UIPanel>> m_Panels;
        std::string m_IniFilename;

        // Internal rendering helpers
        void BeginUI();
        void RenderPanels();
        void EndUI();
    };

} // namespace Vanguard::core
