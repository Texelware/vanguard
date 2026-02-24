#include "Vanguard/Platform/Windows/DX12Context.h"
#include "Vanguard/Core/Log.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include <stdexcept>
#include <iostream>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

namespace Vanguard::platform
{
    static const uint32_t BufferCount = 2;

    DX12Context::DX12Context(GLFWwindow* window)
        : m_Window(window)
    {
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        m_Width = width;
        m_Height = height;

        Initialize();
    }

    DX12Context::~DX12Context()
    {
        WaitForIdle();
        
        m_NvrhiDevice = nullptr;

        if (m_FenceEvent)
        {
            CloseHandle(m_FenceEvent);
        }
    }

    void DX12Context::Initialize()
    {
        CreateFactory();
        CreateDevice();
        CreateCommandQueues();
        CreateSwapChain();
        CreateDescriptorHeaps();
        CreateRTVs();
        
        for (int i = 0; i < BufferCount; ++i)
        {
            if (FAILED(m_Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_CommandAllocators[i]))))
            {
               throw std::runtime_error("Failed to create Command Allocator");
            }
        }
        if (FAILED(m_Device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_CommandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&m_CommandList))))
        {
            throw std::runtime_error("Failed to create Command List");
        }
        m_CommandList->Close();

        CreateNvrhiDevice(); 

        m_Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_Fence));
        m_FenceValue = 1;
        m_FenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
        
        for (uint32_t i = 0; i < BufferCount; ++i) m_FrameFenceValues[i] = 0;
    }

    void DX12Context::CreateFactory()
    {
        UINT createFactoryFlags = 0;
#if defined(_DEBUG)
        ComPtr<ID3D12Debug> debugController;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
        {
            debugController->EnableDebugLayer();
            createFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
        }
#endif
        CreateDXGIFactory2(createFactoryFlags, IID_PPV_ARGS(&m_Factory));
    }

    void DX12Context::CreateDevice()
    {
        ComPtr<IDXGIAdapter1> adapter;
        for (UINT i = 0; m_Factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i)
        {
            DXGI_ADAPTER_DESC1 desc;
            adapter->GetDesc1(&desc);
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;

            if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_Device))))
            {
                break;
            }
        }
        
        if (!m_Device)
        {
            VG_CORE_ERROR("Failed to create D3D12 Device!");
            throw std::runtime_error("Failed to create D3D12 Device");
        }
    }

    void DX12Context::CreateCommandQueues()
    {
        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

        m_Device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_GraphicsQueue));
    }

    void DX12Context::CreateSwapChain()
    {
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.BufferCount = BufferCount;
        swapChainDesc.Width = this->m_Width;
        swapChainDesc.Height = this->m_Height;
        swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        swapChainDesc.SampleDesc.Count = 1;

        ComPtr<IDXGISwapChain1> swapChain;
        HWND hwnd = glfwGetWin32Window(this->m_Window);
        
        this->m_Factory->CreateSwapChainForHwnd(
            this->m_GraphicsQueue.Get(),
            hwnd,
            &swapChainDesc,
            nullptr,
            nullptr,
            &swapChain
        );

        swapChain.As(&this->m_SwapChain);
        this->m_CurrentBackBufferIndex = this->m_SwapChain->GetCurrentBackBufferIndex();
    }

    void DX12Context::CreateDescriptorHeaps()
    {
        D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
        rtvHeapDesc.NumDescriptors = BufferCount;
        rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        
        if (FAILED(m_Device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_RtvHeap))))
        {
             VG_CORE_ERROR("Failed to create RTV Descriptor Heap!");
             throw std::runtime_error("RTV Heap Creation Failed");
        }

        D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc = {};
        srvHeapDesc.NumDescriptors = 1024; 
        srvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        srvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        
        if (FAILED(m_Device->CreateDescriptorHeap(&srvHeapDesc, IID_PPV_ARGS(&m_SrvHeap))))
        {
             VG_CORE_ERROR("Failed to create SRV Descriptor Heap!");
             throw std::runtime_error("SRV Heap Creation Failed");
        }
    }

    void DX12Context::CreateRTVs()
    {
        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_RtvHeap->GetCPUDescriptorHandleForHeapStart();
        UINT rtvDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

        for (UINT i = 0; i < BufferCount; i++)
        {
            if (SUCCEEDED(m_SwapChain->GetBuffer(i, IID_PPV_ARGS(&m_BackBuffers[i]))))
            {
                m_Device->CreateRenderTargetView(m_BackBuffers[i].Get(), nullptr, rtvHandle);
                rtvHandle.ptr += rtvDescriptorSize;
            }
        }
    }

    // Simple NVRHI message callback that routes to VG_CORE_ERROR/WARN
    class NvrhiLogger : public nvrhi::IMessageCallback
    {
    public:
        void message(nvrhi::MessageSeverity severity, const char* messageText) override
        {
            switch (severity)
            {
                case nvrhi::MessageSeverity::Fatal:
                case nvrhi::MessageSeverity::Error:
                    VG_CORE_ERROR("[NVRHI] {}", messageText);
                    break;
                case nvrhi::MessageSeverity::Warning:
                    VG_CORE_WARN("[NVRHI] {}", messageText);
                    break;
                default:
                    VG_CORE_INFO("[NVRHI] {}", messageText);
                    break;
            }
        }
    };

    static NvrhiLogger s_NvrhiLogger;

    void DX12Context::CreateNvrhiDevice()
    {
        nvrhi::d3d12::DeviceDesc deviceDesc;
        deviceDesc.errorCB = &s_NvrhiLogger;   // ← now surfaces all NVRHI errors
        deviceDesc.pDevice = m_Device.Get();
        deviceDesc.pGraphicsCommandQueue = m_GraphicsQueue.Get();
        
        m_NvrhiDevice = nvrhi::d3d12::createDevice(deviceDesc);

        if (!m_NvrhiDevice)
        {
            VG_CORE_ERROR("Failed to create NVRHI DX12 Device!");
            throw std::runtime_error("Failed to create NVRHI DX12 Device");
        }
    }


    void DX12Context::BeginFrame()
    {
        if (m_FrameFenceValues[m_CurrentBackBufferIndex] != 0 &&
            m_Fence->GetCompletedValue() < m_FrameFenceValues[m_CurrentBackBufferIndex])
        {
            if (FAILED(m_Fence->SetEventOnCompletion(m_FrameFenceValues[m_CurrentBackBufferIndex], m_FenceEvent)))
            {
                throw std::runtime_error("Failed to wait on fence");
            }
            WaitForSingleObjectEx(m_FenceEvent, INFINITE, FALSE);
        }

        if (FAILED(m_CommandAllocators[m_CurrentBackBufferIndex]->Reset()))
        {
            throw std::runtime_error("Failed to reset command allocator");
        }

        if (FAILED(m_CommandList->Reset(m_CommandAllocators[m_CurrentBackBufferIndex].Get(), nullptr)))
        {
            throw std::runtime_error("Failed to reset command list");
        }
        
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        barrier.Transition.pResource = m_BackBuffers[m_CurrentBackBufferIndex].Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        m_CommandList->ResourceBarrier(1, &barrier);

        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = m_RtvHeap->GetCPUDescriptorHandleForHeapStart();
        UINT rtvDescriptorSize = m_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        rtvHandle.ptr += m_CurrentBackBufferIndex * rtvDescriptorSize;

        m_CommandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
        
        const float clearColor[] = { 0.1f, 0.1f, 0.1f, 1.0f };
        m_CommandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
    }

    void DX12Context::EndFrame()
    {
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
        barrier.Transition.pResource = m_BackBuffers[m_CurrentBackBufferIndex].Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        m_CommandList->ResourceBarrier(1, &barrier);

        if (FAILED(m_CommandList->Close()))
        {
             throw std::runtime_error("Failed to close command list");
        }
        
        ID3D12CommandList* ppCommandLists[] = { m_CommandList.Get() };
        m_GraphicsQueue->ExecuteCommandLists(1, ppCommandLists);

        if (FAILED(m_SwapChain->Present(1, 0)))
        {
             VG_CORE_ERROR("Present Failed");
        }

        const uint64_t currentFenceValue = m_FenceValue;
        if (FAILED(m_GraphicsQueue->Signal(m_Fence.Get(), currentFenceValue)))
        {
             throw std::runtime_error("Fence Signal Failed");
        }
        
        m_FrameFenceValues[m_CurrentBackBufferIndex] = currentFenceValue;
        m_FenceValue++; 
        
        m_CurrentBackBufferIndex = m_SwapChain->GetCurrentBackBufferIndex();
    }

    void DX12Context::OnWindowResized()
    {
        this->WaitForIdle();
        
        // Release all back buffer references
        for (int i = 0; i < BufferCount; ++i)
        {
            this->m_BackBuffers[i].Reset();
            // Reset fence values for each frame since we're creating new buffers
            this->m_FrameFenceValues[i] = 0;
        }

        int width, height;
        glfwGetWindowSize(this->m_Window, &width, &height);
        this->m_Width = width;
        this->m_Height = height;

        this->m_SwapChain->ResizeBuffers(BufferCount, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);
        
        // Get the actual current back buffer index from the swapchain
        this->m_CurrentBackBufferIndex = this->m_SwapChain->GetCurrentBackBufferIndex();

        // Recreate RTVs for the new back buffers
        this->CreateRTVs();
    }

    void DX12Context::WaitForIdle()
    {
        m_GraphicsQueue->Signal(m_Fence.Get(), m_FenceValue);
        m_Fence->SetEventOnCompletion(m_FenceValue, m_FenceEvent);
        WaitForSingleObject(m_FenceEvent, INFINITE);
        m_FenceValue++;
    }
}
