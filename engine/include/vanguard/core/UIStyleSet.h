#pragma once

#include <unordered_map>
#include <string>

// Forward declare ImFont to avoid exposing ImGui in public header
struct ImFont;

namespace Vanguard::core
{
    /**
     * @brief Font descriptor containing font properties
     */
    struct FontInfo
    {
        std::string FilePath;
        float Size;
        ImFont* LoadedFont = nullptr;
    };

    /**
     * @brief Centralized UI style registry for consistent theming
     * 
     * Manages named font styles for consistent UI across the editor.
     * Fonts are registered by name and can be retrieved by style name.
     * 
     * Example usage:
     *   UIStyleSet::Get().RegisterFont("TitleFont", "assets/fonts/Roboto-Bold.ttf", 16.0f);
     *   ImFont* font = UIStyleSet::Get().GetFont("TitleFont");
     */
    class UIStyleSet
    {
    public:
        /**
         * @brief Get the singleton instance
         */
        static UIStyleSet& Get();

        /**
         * @brief Register a new font style
         * @param styleName Unique identifier for this font style (e.g., "NormalFont", "TitleFont")
         * @param filePath Path to the .ttf font file
         * @param size Font size in pixels
         */
        void RegisterFont(const std::string& styleName, const std::string& filePath, float size);

        /**
         * @brief Get a loaded font by style name
         * @param styleName The name of the font style
         * @return Pointer to ImFont or nullptr if not found
         */
        ImFont* GetFont(const std::string& styleName) const;

        /**
         * @brief Check if a font style exists
         * @param styleName The name to check
         * @return true if the style exists
         */
        bool HasFont(const std::string& styleName) const;

        /**
         * @brief Get all registered fonts (used internally by UISubsystem)
         */
        std::unordered_map<std::string, FontInfo>& GetAllFonts() { return m_Fonts; }

        /**
         * @brief Initialize default font styles for the editor
         * Called by UISubsystem during initialization
         */
        void InitializeDefaultStyles();

    private:
        UIStyleSet() = default;
        std::unordered_map<std::string, FontInfo> m_Fonts;
    };

}
