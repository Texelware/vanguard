#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Platform/FileSystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/UIStyleSet.h"
#include <cstring>

// ImGui backend implementation - abstracted from public API
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>
#include <GLFW/glfw3.h>
#include "Vanguard/Platform/GraphicsContext.h"

// Icon font for UI icons
#include <IconsFontAwesome6.h>

namespace Vanguard::core
{

    std::vector<std::type_index> UISubsystem::GetDependencies() const
    {
        return { DependsOn<WindowSubsystem>(), DependsOn<RenderingSubsystem>() };
    }

    UISubsystem::~UISubsystem() = default;

    void UISubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing UI System...");

        m_WindowSubsystem = GetDependency<WindowSubsystem>();
        m_RenderingSubsystem = GetDependency<RenderingSubsystem>();
        if (!m_WindowSubsystem || !m_RenderingSubsystem) return;

        m_GraphicsContext = m_RenderingSubsystem->GetGraphicsContext();
        if(!m_GraphicsContext)
        {
             VG_CORE_ERROR("UISubsystem: Failed to get GraphicsContext from RenderingSubsystem!");
             return;
        }

        // Create and configure ImGui context with docking and viewport support
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();

        
        auto configDir = platform::FileSystem::Get().GetExecutableDirectory() / "config" / "editor" / "layout";
        if (!platform::FileSystem::Get().DirectoryExists(configDir))
        {
            platform::FileSystem::Get().CreateDirectories(configDir);
        }

        m_IniFilename = (configDir / "default.ini").string();
        io.IniFilename = m_IniFilename.c_str();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
      
        // Load custom fonts from the centralized style registry
        UIStyleSet::Get().InitializeDefaultStyles();
        
        // Load all registered fonts from the style set
        auto& allFonts = UIStyleSet::Get().GetAllFonts();
        bool anyFontLoaded = false;
        bool mediumFontFound = false;
        
        // 1. Load all fonts EXCEPT MediumFont first
        for (auto& [styleName, fontInfo] : allFonts)
        {
            if (styleName == "MediumFont")
            {
                mediumFontFound = true;
                continue;
            }

            ImFont* font = io.Fonts->AddFontFromFileTTF(
                fontInfo.FilePath.c_str(),
                fontInfo.Size
            );
            
            if (font)
            {
                fontInfo.LoadedFont = font;
                anyFontLoaded = true;
                VG_CORE_INFO("Loaded font style: '{}' -> {} ({}px)", 
                    styleName, fontInfo.FilePath, fontInfo.Size);
            }
            else
            {
                VG_CORE_WARN("Failed to load font '{}' from: {}", styleName, fontInfo.FilePath);
            }
        }
        
        // 2. Load MediumFont LAST (so it's the target for icon merging)
        float mediumFontSize = 12.0f; // Default fallback
        if (mediumFontFound)
        {
            auto& fontInfo = allFonts["MediumFont"];
            mediumFontSize = fontInfo.Size;
            ImFont* font = io.Fonts->AddFontFromFileTTF(
                fontInfo.FilePath.c_str(),
                fontInfo.Size
            );
            
            if (font)
            {
                fontInfo.LoadedFont = font;
                io.FontDefault = font;
                anyFontLoaded = true;
                VG_CORE_INFO("Loaded font style: 'MediumFont' -> {} ({}px) (Set as Default)", 
                    fontInfo.FilePath, fontInfo.Size);
            }
            else
            {
                VG_CORE_WARN("Failed to load MediumFont from: {}", fontInfo.FilePath);
            }
        }
        
        if (anyFontLoaded)
        {
            // Merge icon font into the default font atlas (which appends to the last loaded font - MediumFont)
            ImFontConfig iconConfig;
            iconConfig.MergeMode = true;
            iconConfig.PixelSnapH = true;
            iconConfig.GlyphMinAdvanceX = mediumFontSize; // Match base font for alignment
            
            static const ImWchar icon_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
            
            // Use FileSystem to get the absolute path for the icon font
            std::string iconFontPath = platform::FileSystem::Get().GetEngineAssetPath("fonts/fa-solid-900.ttf").string();
            
            ImFont* iconFont = io.Fonts->AddFontFromFileTTF(
                iconFontPath.c_str(), 
                mediumFontSize,  // Icon size MUST match base font size for proper rendering
                &iconConfig, 
                icon_ranges
            );
            
            if (iconFont)
            {
                VG_CORE_INFO("Loaded FontAwesome icon font (merged into MediumFont at {}px)", mediumFontSize);
            }
            else
            {
                VG_CORE_WARN("Failed to load FontAwesome icons from {}", iconFontPath);
            }
            // Set global scale for UI readability
            io.FontGlobalScale = 1.20f;
        }
        else
        {
            // Fallback to default ImGui font if no custom fonts loaded
            VG_CORE_WARN("No custom fonts loaded, using ImGui default font");
            io.FontGlobalScale = 1.15f; // Set global scale for default font
        }
        
        // Apply base dark theme
        ImGui::StyleColorsDark();
        
        ImGuiStyle& style = ImGui::GetStyle();
        ImVec4* colors = style.Colors;
        
        // Professional dark theme: minimal color with high contrast for readability
        colors[ImGuiCol_Text]                   = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
        colors[ImGuiCol_TextDisabled]           = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
        colors[ImGuiCol_WindowBg]               = ImVec4(0.06f, 0.06f, 0.06f, 0.94f);
        colors[ImGuiCol_ChildBg]                = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_PopupBg]                = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
        colors[ImGuiCol_Border]                 = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
        colors[ImGuiCol_BorderShadow]           = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_FrameBg]                = ImVec4(0.16f, 0.29f, 0.48f, 0.54f);
        colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.26f, 0.59f, 0.98f, 0.40f);
        colors[ImGuiCol_FrameBgActive]          = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
        colors[ImGuiCol_TitleBg]                = ImVec4(0.04f, 0.04f, 0.04f, 1.00f);
        colors[ImGuiCol_TitleBgActive]          = ImVec4(0.00f, 0.00f, 0.00f, 0.51f);
        colors[ImGuiCol_TitleBgCollapsed]       = ImVec4(0.16f, 0.29f, 0.48f, 1.00f);
        colors[ImGuiCol_MenuBarBg]              = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
        colors[ImGuiCol_ScrollbarBg]            = ImVec4(0.02f, 0.02f, 0.02f, 0.53f);
        colors[ImGuiCol_ScrollbarGrab]          = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered]   = ImVec4(0.41f, 0.41f, 0.41f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive]    = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
        colors[ImGuiCol_CheckMark]              = ImVec4(0.94f, 0.94f, 0.94f, 1.00f);
        colors[ImGuiCol_SliderGrab]             = ImVec4(0.51f, 0.51f, 0.51f, 0.70f);
        colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.66f, 0.66f, 0.66f, 1.00f);
        colors[ImGuiCol_Button]                 = ImVec4(0.44f, 0.44f, 0.44f, 0.40f);
        colors[ImGuiCol_ButtonHovered]          = ImVec4(0.46f, 0.47f, 0.48f, 1.00f);
        colors[ImGuiCol_ButtonActive]           = ImVec4(0.42f, 0.42f, 0.42f, 1.00f);
        colors[ImGuiCol_Header]                 = ImVec4(0.70f, 0.70f, 0.70f, 0.31f);
        colors[ImGuiCol_HeaderHovered]          = ImVec4(0.70f, 0.70f, 0.70f, 0.80f);
        colors[ImGuiCol_HeaderActive]           = ImVec4(0.48f, 0.50f, 0.52f, 1.00f);
        colors[ImGuiCol_Separator]              = ImVec4(0.43f, 0.43f, 0.50f, 0.50f);
        colors[ImGuiCol_SeparatorHovered]       = ImVec4(0.72f, 0.72f, 0.72f, 0.78f);
        colors[ImGuiCol_SeparatorActive]        = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
        colors[ImGuiCol_ResizeGrip]             = ImVec4(0.91f, 0.91f, 0.91f, 0.25f);
        colors[ImGuiCol_ResizeGripHovered]      = ImVec4(0.81f, 0.81f, 0.81f, 0.67f);
        colors[ImGuiCol_ResizeGripActive]       = ImVec4(0.46f, 0.46f, 0.46f, 0.95f);
        colors[ImGuiCol_Tab]                    = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
        colors[ImGuiCol_TabHovered]             = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
        colors[ImGuiCol_TabActive]              = ImVec4(0.20f, 0.20f, 0.20f, 0.36f);
        colors[ImGuiCol_TabUnfocused]           = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
        colors[ImGuiCol_TabUnfocusedActive]     = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
        colors[ImGuiCol_DockingPreview]         = ImVec4(0.33f, 0.67f, 0.86f, 1.00f);
        colors[ImGuiCol_DockingEmptyBg]         = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
        colors[ImGuiCol_PlotLines]              = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
        colors[ImGuiCol_PlotLinesHovered]       = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
        colors[ImGuiCol_PlotHistogram]          = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
        colors[ImGuiCol_PlotHistogramHovered]   = ImVec4(1.00f, 0.00f, 0.00f, 1.00f);
        colors[ImGuiCol_TableHeaderBg]          = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
        colors[ImGuiCol_TableBorderStrong]      = ImVec4(0.00f, 0.00f, 0.00f, 0.52f);
        colors[ImGuiCol_TableBorderLight]       = ImVec4(0.28f, 0.28f, 0.28f, 0.29f);
        colors[ImGuiCol_TableRowBg]             = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        colors[ImGuiCol_TableRowBgAlt]          = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        colors[ImGuiCol_TextSelectedBg]         = ImVec4(0.87f, 0.87f, 0.87f, 0.35f);
        colors[ImGuiCol_DragDropTarget]         = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
        colors[ImGuiCol_NavHighlight]           = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
        colors[ImGuiCol_NavWindowingHighlight]  = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
        colors[ImGuiCol_NavWindowingDimBg]      = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
        colors[ImGuiCol_ModalWindowDimBg]       = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);
        
        // Configure style parameters: sharp corners and tight spacing for professional appearance
        style.FramePadding      = ImVec2(4, 2);
        style.ItemSpacing       = ImVec2(10, 2);
        style.ItemInnerSpacing  = ImVec2(6, 4);
        style.Alpha             = 0.95f;
        style.WindowRounding    = 0.0f;
        style.ChildRounding     = 0.0f;
        style.FrameRounding     = 0.0f;
        style.PopupRounding     = 0.0f;
        style.ScrollbarRounding = 0.0f;
        style.GrabRounding      = 0.0f;
        style.TabRounding       = 0.0f;
        style.WindowTitleAlign  = ImVec2(0.50f, 0.50f);
        style.WindowBorderSize  = 1.0f;
        style.ChildBorderSize   = 1.0f;
        style.PopupBorderSize   = 1.0f;
        style.FrameBorderSize   = 1.0f;
        style.TabBorderSize     = 1.0f;
        style.IndentSpacing     = 25.0f;

        auto window = m_WindowSubsystem->GetWindow();
        GLFWwindow* glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());

        // Initialize Vulkan context is now handled by RenderingSubsystem
        // m_GraphicsContext = CreateScope<platform::GraphicsContext>(glfwWindow);

        // Initialize ImGui for GLFW + Vulkan
        ImGui_ImplGlfw_InitForVulkan(glfwWindow, true);

        ImGui_ImplVulkan_InitInfo init_info = {};
        init_info.ApiVersion = VK_API_VERSION_1_0;
        init_info.Instance = m_GraphicsContext->GetInstance();
        init_info.PhysicalDevice = m_GraphicsContext->GetPhysicalDevice();
        init_info.Device = m_GraphicsContext->GetDevice();
        init_info.QueueFamily = 0; // Graphics queue family
        init_info.Queue = m_GraphicsContext->GetGraphicsQueue();
        init_info.PipelineCache = VK_NULL_HANDLE;
        init_info.DescriptorPool = m_GraphicsContext->GetDescriptorPool();
        init_info.MinImageCount = m_GraphicsContext->GetMinImageCount();
        init_info.ImageCount = m_GraphicsContext->GetImageCount();
        init_info.Allocator = nullptr;
        init_info.CheckVkResultFn = nullptr;

        // Configure pipeline info for main viewport
        init_info.PipelineInfoMain.RenderPass = m_GraphicsContext->GetRenderPass();
        init_info.PipelineInfoMain.Subpass = 0;
        init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

        ImGui_ImplVulkan_Init(&init_info);
        
        VG_CORE_INFO("UI System initialized (Backend: Dear ImGui + Vulkan)");
    }

    void UISubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down UI System...");
        m_Panels.clear();
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        
        m_GraphicsContext = nullptr; // Reset pointer, do not delete
    }

    void UISubsystem::Tick(float DeltaTime)
    {
        BeginUI();
        RenderPanels();
        EndUI();
    }

    void UISubsystem::RegisterPanel(UIPanel* panel)
    {
        if (panel)
        {
            VG_CORE_INFO("Registering UI panel: {}", panel->GetPanelName());
            m_Panels.push_back(Ref<UIPanel>(panel));
        }
    }

    void UISubsystem::UnregisterPanel(UIPanel* panel)
    {
        for (auto it = m_Panels.begin(); it != m_Panels.end(); ++it)
        {
            if (it->get() == panel)
            {
                m_Panels.erase(it);
                break;
            }
        }
    }

    UIPanel* UISubsystem::GetPanel(const char* name)
    {
        for (const auto& panel : m_Panels)
        {
            if (strcmp(panel->GetPanelName(), name) == 0)
            {
                return panel.get();
            }
        }
        return nullptr;
    }

    void UISubsystem::BeginUI()
    {
        // Frame is now begun by RenderingSubsystem
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void UISubsystem::RenderPanels()
    {
        // Enable docking over the main viewport for flexible panel layout
        ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

        for (const auto& panel : m_Panels)
        {
            if (panel->IsVisible())
            {
                panel->OnRender();
            }
        }
    }

    void UISubsystem::EndUI()
    {
        ImGui::Render();
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), m_GraphicsContext->GetCurrentCommandBuffer());

        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }
    }

} 
