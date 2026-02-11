#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/UIPanel.h"
#include <vector>

#include <typeindex>
#include <string>

namespace Vanguard::core
{
    class WindowSubsystem;
}

namespace Vanguard::platform
{
    class VulkanContext;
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
        UISubsystem() = default;
        ~UISubsystem() override; // Defined in .cpp due to VulkanContext forward declaration

        // Subsystem Lifecycle
        void Initialize() override;
        void Shutdown() override;
        void Tick(float DeltaTime) override;
        int32_t GetTickPriority() const override { return 900; } // Render UI last
        const char* GetSubsystemName() const override { return "UISubsystem"; }
        std::vector<std::type_index> GetDependencies() const override;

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
         * @brief Get all registered panels
         * @return Reference to the panels vector
         */
        const std::vector<Ref<UIPanel>>& GetPanels() const { return m_Panels; }

    private:
        WindowSubsystem* m_WindowSubsystem = nullptr;
        Scope<platform::VulkanContext> m_VulkanContext;

        std::vector<Ref<UIPanel>> m_Panels;
        std::string m_IniFilename;

        // Internal rendering helpers
        void BeginFrame();
        void RenderPanels();
        void EndFrame();
    };

} // namespace Vanguard::core
