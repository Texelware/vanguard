#include "Vanguard/Core/Subsystems/UISubsystem.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Core/Log.h"

// Implementation details (ImGui) are hidden here
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

namespace Vanguard::core
{

    std::vector<std::type_index> UISubsystem::GetDependencies() const
    {
        return { DependsOn<WindowSubsystem>() };
    }

    void UISubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing UI System...");

        m_WindowSubsystem = GetDependency<WindowSubsystem>();
        if (!m_WindowSubsystem) return;

        // Initialize ImGui Implementation
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

        ImGui::StyleColorsDark();

        auto window = m_WindowSubsystem->GetWindow();
        GLFWwindow* glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());

        ImGui_ImplGlfw_InitForOpenGL(glfwWindow, true);
        ImGui_ImplOpenGL3_Init("#version 450");
        
        VG_CORE_INFO("UI System initialized (Backend: Dear ImGui)");
    }

    void UISubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down UI System...");
        m_Panels.clear();
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void UISubsystem::Tick(float DeltaTime)
    {
        BeginFrame();
        RenderPanels();
        EndFrame();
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

    void UISubsystem::BeginFrame()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void UISubsystem::RenderPanels()
    {
        // Dockspace is an implementation detail of our UI layout
        // Use 0 as ID for default behavior in newer ImGui versions
        ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

        for (const auto& panel : m_Panels)
        {
            if (panel->IsVisible())
            {
                panel->OnRender();
            }
        }
    }

    void UISubsystem::EndFrame()
    {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            GLFWwindow* backup = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup);
        }
    }

} // namespace Vanguard::core
