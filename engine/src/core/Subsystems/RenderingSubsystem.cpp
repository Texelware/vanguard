#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Renderer.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Platform/Vulkan/VulkanContext.h"
#include "Vanguard/Platform/Windows/DX12Context.h"
#include <GLFW/glfw3.h>

namespace Vanguard::core
{
    class NvrhiMessageCallback : public nvrhi::IMessageCallback
    {
    public:
        void message(nvrhi::MessageSeverity severity, const char* messageText) override
        {
            switch (severity)
            {
            case nvrhi::MessageSeverity::Info:
                VG_CORE_INFO("NVRHI [Info]: {0}", messageText);
                break;
            case nvrhi::MessageSeverity::Warning:
                VG_CORE_WARN("NVRHI [Warning]: {0}", messageText);
                break;
            case nvrhi::MessageSeverity::Error:
                VG_CORE_ERROR("NVRHI [Error]: {0}", messageText);
                break;
            case nvrhi::MessageSeverity::Fatal:
                VG_CORE_ERROR("NVRHI [Fatal]: {0}", messageText);
                break;
            }
        }
    };

    RenderingSubsystem::RenderingSubsystem() = default;

    RenderingSubsystem::~RenderingSubsystem()
    {
        Shutdown();
    }

    std::vector<std::type_index> RenderingSubsystem::GetDependencies() const
    {
        return { DependsOn<WindowSubsystem>() };
    }

    void RenderingSubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing Rendering Subsystem...");

        m_WindowSubsystem = GetDependency<WindowSubsystem>();
        if (!m_WindowSubsystem)
        {
            VG_CORE_ERROR("RenderingSubsystem failed to get WindowSubsystem!");
            return;
        }

        auto window = m_WindowSubsystem->GetWindow();
        GLFWwindow* glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());

        // Select API (Switching to DX12)
        VG_CORE_INFO("Backend: DX12");
        m_GraphicsContext = CreateScope<platform::DX12Context>(glfwWindow);

        if (!m_GraphicsContext)
        {
            VG_CORE_ERROR("Failed to create Graphics Context!");
            return;
        }

        // Get NVRHI Device (Created by the Context)
        m_NvrhiDevice = m_GraphicsContext->GetDevice();

        if (m_NvrhiDevice)
        {
            VG_CORE_INFO("NVRHI Device initialized successfully.");
            
            // Initialize Renderer
            m_Renderer = std::make_unique<Renderer>();
            
            int width = m_WindowSubsystem->GetWindow()->GetWidth();
            int height = m_WindowSubsystem->GetWindow()->GetHeight();
            
            m_Renderer->Initialize(m_NvrhiDevice, width, height);
        }
    }

    void RenderingSubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down Rendering Subsystem...");
        if (m_NvrhiDevice)
        {
            m_NvrhiDevice->waitForIdle();
            m_Renderer.reset(); 
            m_NvrhiDevice = nullptr;
        }
        m_GraphicsContext.reset();
    }

    void RenderingSubsystem::Tick(float DeltaTime)
    {
        if (m_Renderer)
        {
            m_Renderer->BeginFrame();
            
            static float time = 0.0f;
            time += DeltaTime;
            
            m_Renderer->EndFrame();
        }
    }

    void RenderingSubsystem::BeginFrame()
    {
        if (m_GraphicsContext)
        {
            m_GraphicsContext->BeginFrame();
        }
    }

    void RenderingSubsystem::EndFrame()
    {
        if (m_GraphicsContext)
        {
            m_GraphicsContext->EndFrame();
        }

        if (m_NvrhiDevice)
        {
            m_NvrhiDevice->runGarbageCollection();
        }
    }
}
