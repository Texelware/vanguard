#define VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
#define VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL 1
#include <vulkan/vulkan.hpp>

#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"
#include "Vanguard/Core/Renderer.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/Window.h"
#include <nvrhi/vulkan.h>
#include <GLFW/glfw3.h>

VULKAN_HPP_DEFAULT_DISPATCH_LOADER_DYNAMIC_STORAGE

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

        // Init Vulkan Context
        auto window = m_WindowSubsystem->GetWindow();
        GLFWwindow* glfwWindow = static_cast<GLFWwindow*>(window->GetNativeWindow());
        m_GraphicsContext = CreateScope<platform::GraphicsContext>(glfwWindow);

        // Init NVRHI
        nvrhi::vulkan::DeviceDesc deviceDesc;
        
        m_MessageCallback = std::make_unique<NvrhiMessageCallback>();
        deviceDesc.errorCB = m_MessageCallback.get();

        // Initialize the dynamic dispatcher used by vulkan.hpp
        // This is necessary because we defined VULKAN_HPP_DISPATCH_LOADER_DYNAMIC 1
        // and we must initialize the function pointers before any vulkan.hpp function call.
        {
            auto& dispatcher = VULKAN_HPP_DEFAULT_DISPATCHER;
            dispatcher.init(vkGetInstanceProcAddr);
            dispatcher.init(vk::Instance(m_GraphicsContext->GetInstance()));
            dispatcher.init(vk::Device(m_GraphicsContext->GetDevice()));
        }

        deviceDesc.instance = m_GraphicsContext->GetInstance();
        deviceDesc.physicalDevice = m_GraphicsContext->GetPhysicalDevice();
        deviceDesc.device = m_GraphicsContext->GetDevice();
        
        deviceDesc.graphicsQueue = m_GraphicsContext->GetGraphicsQueue();
        deviceDesc.graphicsQueueIndex = static_cast<int>(m_GraphicsContext->GetGraphicsQueueFamilyIndex());
        
        // Use the same queue for compute and transfer for now if supported, or separate if needed.
        // For simplicity, we assume the graphics queue supports everything or we use the same queue family.
        deviceDesc.computeQueue = m_GraphicsContext->GetGraphicsQueue(); 
        deviceDesc.computeQueueIndex = static_cast<int>(m_GraphicsContext->GetGraphicsQueueFamilyIndex());
        
        deviceDesc.transferQueue = m_GraphicsContext->GetGraphicsQueue();
        deviceDesc.transferQueueIndex = static_cast<int>(m_GraphicsContext->GetGraphicsQueueFamilyIndex());

        // Pass extensions. NVRHI needs to know what extensions are enabled.
        // VulkanContext enables KHR_SWAPCHAIN by default.
        std::vector<std::string> enabledExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME
        };

        // Convert to const char* for NVRHI
        std::vector<const char*> extensionPtrs;
        for (const auto& ext : enabledExtensions)
        {
            extensionPtrs.push_back(ext.c_str());
        }

        deviceDesc.deviceExtensions = extensionPtrs.data();
        deviceDesc.numDeviceExtensions = extensionPtrs.size();

        m_NvrhiDevice = nvrhi::vulkan::createDevice(deviceDesc);

        if (!m_NvrhiDevice)
        {
            VG_CORE_ERROR("Failed to create NVRHI device!");
        }
        else
        {
            VG_CORE_INFO("NVRHI Device initialized successfully.");
            
            // Initialize Renderer
            m_Renderer = std::make_unique<Renderer>();
            
            // Get window size for initial setup
            // Get window size for initial setup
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
            // Wait for idle?
            m_NvrhiDevice->waitForIdle();
            m_Renderer.reset(); // Destroy renderer before device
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
