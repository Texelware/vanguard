#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Renderer.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/Window.h"
#include "Vanguard/Platform/Vulkan/VulkanContext.h"
#include "Vanguard/Platform/Windows/DX12Context.h"
#include <GLFW/glfw3.h>

#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Assets/ModelLoader.h"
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
        return { DependsOn<WindowSubsystem>(), DependsOn<AssetManagerSubsystem>() };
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

        // Register Asset Loaders
        auto assetManager = GetDependency<AssetManagerSubsystem>();
        if (assetManager && m_NvrhiDevice)
        {
            assetManager->RegisterLoader(EAssetType::Mesh, std::make_shared<ModelLoader>(m_NvrhiDevice));
            assetManager->RegisterLoader(EAssetType::Texture, std::make_shared<TextureLoader>(m_NvrhiDevice));
            assetManager->RegisterLoader(EAssetType::Shader, std::make_shared<ShaderLoader>(m_NvrhiDevice));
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
        // Process any pending resize from previous frame BEFORE starting new frame
        // This ensures we use the correct, resized swapchain buffers
        if (m_ResizePending)
        {
            ProcessPendingResize();
        }
        
        // Mark that we're in a frame - don't resize during rendering!
        m_InFrame = true;
        
        // ALWAYS call GraphicsContext->BeginFrame() to properly manage command lists
        // This sets up the command list and cannot be skipped
        if (m_GraphicsContext)
        {
            m_GraphicsContext->BeginFrame();
        }
    }

    void RenderingSubsystem::EndFrame()
    {
        // ALWAYS call EndFrame to properly close the command list
        // Even if we skipped BeginFrame, we need to ensure clean state
        if (m_GraphicsContext)
        {
            m_GraphicsContext->EndFrame();
        }

        if (m_NvrhiDevice && !m_ResizePending)
        {
            // Only run garbage collection if we did actual rendering
            m_NvrhiDevice->runGarbageCollection();
        }
        
        // Mark that we're no longer in a frame
        m_InFrame = false;
        
        // NOW it's safe to process any pending resize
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
}
