#pragma once

namespace Vanguard::core
{
    /**
     * @brief Abstract interface for UI panels
     * 
     * Hides the underlying UI implementation (ImGui) behind a generic interface.
     * Panels render their content in OnRender().
     */
    class UIPanel
    {
    public:
        virtual ~UIPanel() = default;

        /**
         * @brief Render the panel UI
         * Called every frame by the UI system
         */
        virtual void OnRender() = 0;

        /**
         * @brief Get the debug name of this panel
         */
        virtual const char* GetPanelName() const = 0;

        /**
         * @brief Check visibility
         */
        virtual bool IsVisible() const { return m_IsVisible; }

        /**
         * @brief Toggle visibility
         */
        virtual void SetVisible(bool visible) { m_IsVisible = visible; }

    protected:
        bool m_IsVisible = true;
    };

} // namespace Vanguard::core
