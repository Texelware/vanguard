#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Renderer.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Platform/Vulkan/VulkanContext.h"
#include "Vanguard/Platform/Windows/DX12Context.h"
#include <GLFW/glfw3.h>

#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Assets/StaticMeshLoader.h"
#include "Vanguard/Core/Assets/TextureLoader.h"
#include "Vanguard/Core/Assets/ShaderLoader.h"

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
        
        // Subscribe to window resize events
        m_WindowSubsystem->OnWindowResized.AddRaw(this, &RenderingSubsystem::OnWindowResized);

        // Asset Loaders are now registered inside AssetManagerSubsystem where they belong!
    }

    void RenderingSubsystem::PostInitialize(SubsystemManager* subsystemManager)
    {
        // All subsystems are now initialized — safe to look up any peer
        if (m_Renderer && subsystemManager)
        {
            auto* assetManager = subsystemManager->GetSubsystem<AssetManagerSubsystem>();
            if (assetManager)
            {
                VG_CORE_INFO("RenderingSubsystem: Loading shaders (post-init)...");
                m_Renderer->LoadShaders(assetManager);
            }
            else
            {
                VG_CORE_ERROR("RenderingSubsystem::PostInitialize: AssetManagerSubsystem not found in SubsystemManager!");
            }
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
        // Timing logic if needed, but renderer frame begins in BeginFrame now
    }

    void RenderingSubsystem::BeginFrame()
    {
        // Process any pending WINDOW resize from previous frame
        if (m_ResizePending)
        {
            ProcessPendingResize();
        }

        // Process any pending VIEWPORT (pipeline-only) resize from previous frame
        // This is deferred from RequestViewportResize() called mid-frame
        if (m_ViewportResizePending)
        {
            if (m_Renderer)
                m_Renderer->Resize(m_PendingViewportWidth, m_PendingViewportHeight);
            m_ViewportResizePending = false;
        }
        
        // Mark that we're in a frame - don't resize during rendering!
        m_InFrame = true;
        
        // ALWAYS call GraphicsContext->BeginFrame() to properly manage command lists
        // This sets up the command list and cannot be skipped
        if (m_GraphicsContext)
        {
            m_GraphicsContext->BeginFrame();
        }

        if (m_Renderer)
        {
            m_Renderer->BeginFrame();
        }
    }

    void RenderingSubsystem::EndFrame()
    {
        // Flush all queued draw calls and execute the NVRHI (3D) command list.
        // After this, SceneColor is fully rendered and safe for ImGui to sample.
        Flush();

        if (m_Renderer)
        {
            m_Renderer->EndFrame();
        }
        // NOTE: GraphicsContext->EndFrame() (DX12 present) is now in Present()
        // so ImGui can record into the still-open DX12 command list first.
    }

    void RenderingSubsystem::Present()
    {
        // Close and execute the DX12 command list, then present to screen.
        // Called AFTER SubmitUI() so ImGui draw calls are included.
        if (m_GraphicsContext)
        {
            m_GraphicsContext->EndFrame();
        }

        if (m_NvrhiDevice && !m_ResizePending)
        {
            m_NvrhiDevice->runGarbageCollection();
        }

        // Mark that we're no longer in a frame
        m_InFrame = false;

        // NOW it's safe to process any pending window resize
        ProcessPendingResize();
    }

    void RenderingSubsystem::OnWindowResized(uint32_t width, uint32_t height)
    {
        VG_CORE_INFO("RenderingSubsystem: Window resize requested to {0}x{1}", width, height);
        
        // Skip if dimensions are invalid (minimized window)
        if (width == 0 || height == 0)
        {
            return;
        }
        
        // If we're currently rendering a frame, DEFER the resize
        // Resizing mid-frame will delete render targets that are in use!
        if (m_InFrame)
        {
            VG_CORE_WARN("Resize requested mid-frame - deferring until frame completes");
            m_ResizePending = true;
            m_PendingWidth = width;
            m_PendingHeight = height;
            return;
        }
        
        // Safe to resize now (between frames)
        VG_CORE_INFO("RenderingSubsystem: Executing resize to {0}x{1}", width, height);
        
        // CRITICAL: Wait for all GPU work to complete before resizing
        if (m_NvrhiDevice)
        {
            m_NvrhiDevice->waitForIdle();
        }
        
        // Update graphics context (resizes swapchain)
        if (m_GraphicsContext)
        {
            m_GraphicsContext->OnWindowResized();
        }
        
        // Update renderer (resizes render targets)
        if (m_Renderer)
        {
            m_Renderer->Resize(width, height);
        }
    }
    
    void RenderingSubsystem::ProcessPendingResize()
    {
        if (!m_ResizePending)
        {
            return;
        }
        
        VG_CORE_INFO("Processing deferred resize to {0}x{1}", m_PendingWidth, m_PendingHeight);
        
        m_ResizePending = false;
        
        // Now resize with the pending dimensions
        OnWindowResized(m_PendingWidth, m_PendingHeight);
    }
    
    void RenderingSubsystem::SubmitMesh(const DrawCommand& cmd)
    {
        m_DrawQueue.push_back(cmd);
    }

    void RenderingSubsystem::Flush()
    {
        if (!m_DrawQueue.empty())
        {
            if (m_Renderer)
            {
                m_Renderer->Render(m_DrawQueue);
            }
            m_DrawQueue.clear();
        }
    }

    void RenderingSubsystem::RequestViewportResize(int width, int height)
    {
        // Called from ViewportPanel mid-frame. We CANNOT resize now (command list is open).
        // Defer it to the start of the next BeginFrame, before the command list opens.
        m_ViewportResizePending = true;
        m_PendingViewportWidth  = width;
        m_PendingViewportHeight = height;
    }

    void RenderingSubsystem::SetViewProjection(const glm::mat4& viewProjection)
    {
        if (m_Renderer)
        {
            m_Renderer->SetViewProjection(viewProjection);
        }
    }

    void RenderingSubsystem::SetViewMatrix(const glm::mat4& view)
    {
        if (m_Renderer)
            m_Renderer->SetViewMatrix(view);
    }

    void RenderingSubsystem::SetProjectionMatrix(const glm::mat4& proj)
    {
        if (m_Renderer)
            m_Renderer->SetProjectionMatrix(proj);
    }


    void RenderingSubsystem::SetSceneLights(const std::vector<LightData>& lights)
    {
        if (m_Renderer)
        {
            m_Renderer->SetSceneLights(lights);
        }
    }

    void RenderingSubsystem::SetCameraPosition(const glm::vec3& cameraPos)
    {
        if (m_Renderer)
        {
            m_Renderer->SetCameraPosition(cameraPos);
        }
    }

    void RenderingSubsystem::SetSkylightData(const SkylightData& data)
    {
        if (m_Renderer)
        {
            m_Renderer->SetSkylightData(data);
        }
    }

    int RenderingSubsystem::ReadPixelEntityID(int x, int y)
    {
        if (m_Renderer)
        {
            return m_Renderer->ReadPixelEntityID(x, y);
        }
        return -1;
    }
}
