#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include <optional>
#include "Vanguard/Platform/GraphicsContext.h"

struct GLFWwindow;

namespace Vanguard::platform
{
    /**
     * @brief Vulkan implementation of the GraphicsContext interface.
     */
    class VulkanContext : public GraphicsContext
    {
    public:
        struct QueueFamilyIndices
        {
            std::optional<uint32_t> GraphicsFamily;
            std::optional<uint32_t> PresentFamily;

            bool IsComplete() const {
                return GraphicsFamily.has_value() && PresentFamily.has_value();
            }
        };

        struct SwapChainSupportDetails
        {
            VkSurfaceCapabilitiesKHR Capabilities;
            std::vector<VkSurfaceFormatKHR> Formats;
            std::vector<VkPresentModeKHR> PresentModes;
        };

        VulkanContext(GLFWwindow* window);
        ~VulkanContext() override;

        // GraphicsContext Interface Implementation
        void BeginFrame() override;
        void EndFrame() override;
        void OnWindowResized() override;
        void WaitForIdle() override;
        nvrhi::IDevice* GetDevice() override { return m_NvrhiDevice; }

        // Specific Vulkan getters (for ImGui backend, etc.)
        VkInstance GetInstance() const { return m_Instance; }
        VkPhysicalDevice GetPhysicalDevice() const { return m_PhysicalDevice; }
        VkDevice GetVulkanDevice() const { return m_Device; } // Renamed to avoid conflict with GetDevice() interface
        VkQueue GetGraphicsQueue() const { return m_GraphicsQueue; }
        uint32_t GetGraphicsQueueFamilyIndex() const { return m_GraphicsQueueFamily; }
        VkQueue GetPresentQueue() const { return m_PresentQueue; }
        uint32_t GetPresentQueueFamilyIndex() const { return m_PresentQueueFamily; }
        VkRenderPass GetRenderPass() const { return m_RenderPass; }
        VkDescriptorPool GetDescriptorPool() const { return m_DescriptorPool; }
        VkSwapchainKHR GetSwapChain() const { return m_SwapChain; }
        uint32_t GetMinImageCount() const { return m_MinImageCount; }
        uint32_t GetImageCount() const { return static_cast<uint32_t>(m_SwapChainImages.size()); }
        VkFormat GetSwapChainImageFormat() const { return m_SwapChainImageFormat; }
        VkExtent2D GetSwapChainExtent() const { return m_SwapChainExtent; }
        VkCommandBuffer GetCurrentCommandBuffer() const { return m_CommandBuffers[m_CurrentFrame]; }
        
    private:
        void CreateInstance();
        void CreateSurface();
        void PickPhysicalDevice();
        void CreateLogicalDevice();
        void CreateSwapChain();
        void CreateImageViews();
        void CreateRenderPass();
        void CreateFramebuffers();
        void CreateCommandPool();
        void CreateCommandBuffers();
        void CreateSyncObjects();
        void CreateDescriptorPool();
        // NVRHI Initialization
        void CreateNvrhiDevice();

        void CleanupSwapChain();
        void RecreateSwapChain();

        QueueFamilyIndices FindQueueFamilies(VkPhysicalDevice device);
        SwapChainSupportDetails QuerySwapChainSupport(VkPhysicalDevice device);
        VkSurfaceFormatKHR ChooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
        VkPresentModeKHR ChooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes);
        VkExtent2D ChooseSwapExtent(const VkSurfaceCapabilitiesKHR& capabilities);
        bool IsDeviceSuitable(VkPhysicalDevice device);
        bool CheckDeviceExtensionSupport(VkPhysicalDevice device);

        GLFWwindow* m_Window = nullptr;

        VkInstance m_Instance = VK_NULL_HANDLE;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
        VkDevice m_Device = VK_NULL_HANDLE;

        VkQueue m_GraphicsQueue = VK_NULL_HANDLE;
        uint32_t m_GraphicsQueueFamily = 0;
        VkQueue m_PresentQueue = VK_NULL_HANDLE;
        uint32_t m_PresentQueueFamily = 0;

        VkSwapchainKHR m_SwapChain = VK_NULL_HANDLE;
        std::vector<VkImage> m_SwapChainImages;
        VkFormat m_SwapChainImageFormat;
        VkExtent2D m_SwapChainExtent;
        std::vector<VkImageView> m_SwapChainImageViews;
        std::vector<VkFramebuffer> m_SwapChainFramebuffers;

        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
        VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;

        VkCommandPool m_CommandPool = VK_NULL_HANDLE;
        std::vector<VkCommandBuffer> m_CommandBuffers;

        // Synchronization
        static constexpr int MAX_FRAMES_IN_FLIGHT = 2;
        std::vector<VkSemaphore> m_ImageAvailableSemaphores;
        std::vector<VkSemaphore> m_RenderFinishedSemaphores;
        std::vector<VkFence> m_InFlightFences;
        uint32_t m_CurrentFrame = 0;
        uint32_t m_ImageIndex = 0;
        uint32_t m_MinImageCount = 2;

        bool m_FramebufferResized = false;

        // NVRHI Device (Owned by Context now)
        nvrhi::DeviceHandle m_NvrhiDevice;

        std::vector<const char*> m_DeviceExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME,
            VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME
        };
    };
}
