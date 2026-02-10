#include "Vanguard/Core/UIStyleSet.h"
#include "Vanguard/Platform/FileSystem.h"
#include "Vanguard/Core/Log.h"
#include <imgui.h>

namespace Vanguard::core
{
    UIStyleSet& UIStyleSet::Get()
    {
        static UIStyleSet instance;
        return instance;
    }

    void UIStyleSet::RegisterFont(const std::string& styleName, const std::string& filePath, float size)
    {
        FontInfo info;
        info.FilePath = filePath;
        info.Size = size;
        info.LoadedFont = nullptr; // Will be populated during UISubsystem::Initialize()
        
        m_Fonts[styleName] = info;
        // VG_CORE_INFO("Registered font style: '{}' -> {} ({}px)", styleName, filePath, size);
    }

    ImFont* UIStyleSet::GetFont(const std::string& styleName) const
    {
        auto it = m_Fonts.find(styleName);
        if (it != m_Fonts.end())
        {
            return it->second.LoadedFont;
        }
        
        VG_CORE_WARN("Font style '{}' not found in UIStyleSet", styleName);
        return nullptr; // Will fall back to ImGui's default font
    }

    bool UIStyleSet::HasFont(const std::string& styleName) const
    {
        return m_Fonts.find(styleName) != m_Fonts.end();
    }

    void UIStyleSet::InitializeDefaultStyles()
    {
        VG_CORE_INFO("Initializing default font styles...");
        
    
        RegisterFont("NormalFont",  platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-Regular.ttf").string(),  14.0f);
        RegisterFont("BoldFont",    platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-Bold.ttf").string(),     14.0f);
        RegisterFont("LightFont",   platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-Light.ttf").string(),    14.0f);
        
        // Scaled variants for different UI elements
        RegisterFont("SmallFont",   platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-Regular.ttf").string(),  12.0f);
        RegisterFont("MediumFont",  platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-Medium.ttf").string(),   16.0f);
        RegisterFont("LargeFont",   platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-SemiBold.ttf").string(), 18.0f);
        
        // Special purpose fonts
        RegisterFont("TitleFont",   platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-Bold.ttf").string(),     22.0f);
        RegisterFont("HeaderFont",  platform::FileSystem::Get().GetEngineAssetPath("fonts/SpaceGrotesk-SemiBold.ttf").string(), 18.0f);
        
        VG_CORE_INFO("Registered {} Space Grotesk font styles", m_Fonts.size());
    }

}
