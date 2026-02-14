#pragma once

#include "Vanguard/Platform/GraphicsContext.h"
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <nvrhi/d3d12.h>
#include <string>
#include <vector>

struct GLFWwindow;

namespace Vanguard::platform
{
    using Microsoft::WRL::ComPtr;

    class DX12Context : public GraphicsContext
    {
    public:
        DX12Context(GLFWwindow* window);
        ~DX12Context() override;

        // GraphicsContext Interface
        void BeginFrame() override;
        void EndFrame() override;
        void OnWindowResized() override;
        void WaitForIdle() override;
        nvrhi::IDevice* GetDevice() override { return m_NvrhiDevice; }

        // DX12 Specific Accessors
        ID3D12Device* GetD3D12Device() const { return m_Device.Get(); }
        ID3D12CommandQueue* GetGraphicsQueue() const { return m_GraphicsQueue.Get(); }
        IDXGISwapChain4* GetSwapChain() const { return m_SwapChain.Get(); }
        UINT GetCurrentBackBufferIndex() const { return m_CurrentBackBufferIndex; }
        ID3D12DescriptorHeap* GetRTVHeap() const { return m_RtvHeap.Get(); }
        ID3D12DescriptorHeap* GetSRVHeap() const { return m_SrvHeap.Get(); }
        ID3D12GraphicsCommandList* GetCommandList() const { return m_CommandList.Get(); }

    private:
        void Initialize();
        void CreateFactory();
        void CreateDevice();
        void CreateCommandQueues();
        void CreateSwapChain();
        void CreateDescriptorHeaps();
        void CreateRTVs();
        void CreateNvrhiDevice();

        static constexpr uint32_t BufferCount = 2; // Double buffering

        GLFWwindow* m_Window;
        uint32_t m_Width;
        uint32_t m_Height;

        ComPtr<IDXGIFactory4> m_Factory;
        ComPtr<ID3D12Device2> m_Device;
        ComPtr<ID3D12CommandQueue> m_GraphicsQueue;
        ComPtr<IDXGISwapChain4> m_SwapChain;
        ComPtr<ID3D12DescriptorHeap> m_RtvHeap;
        ComPtr<ID3D12DescriptorHeap> m_SrvHeap; // For ImGui
        ComPtr<ID3D12Resource> m_BackBuffers[2];
        
        ComPtr<ID3D12CommandAllocator> m_CommandAllocators[2];
        ComPtr<ID3D12GraphicsCommandList> m_CommandList;
        
        // Synchronization
        ComPtr<ID3D12Fence> m_Fence;
        uint64_t m_FenceValue = 1;
        uint64_t m_FrameFenceValues[2]; // m_FrameFenceValues = {} removed
        HANDLE m_FenceEvent = nullptr;
        uint32_t m_CurrentBackBufferIndex = 0;

        nvrhi::DeviceHandle m_NvrhiDevice;
    };
}
