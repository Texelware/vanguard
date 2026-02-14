#include "Vanguard/Core/UI/DX12ImGuiBackend.h"
#include <backends/imgui_impl_dx12.h>
#include <backends/imgui_impl_glfw.h>
#include <imgui.h>
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{
    void DX12ImGuiBackend::Init(GLFWwindow* window, platform::GraphicsContext* context)
    {
        m_Context = static_cast<platform::DX12Context*>(context);
        
        auto* device = m_Context->GetD3D12Device();
        auto* srvHeap = m_Context->GetSRVHeap();
        
        if (!srvHeap)
        {
            VG_CORE_ERROR("DX12ImGuiBackend: SRV Heap is NULL!");
            return;
        }

        VG_CORE_INFO("DX12ImGuiBackend: Initializing ImGui DX12 with Device: {}, SRV Heap: {}", (void*)device, (void*)srvHeap);

        m_SrvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
        
        // Slot 0 for Font
        D3D12_CPU_DESCRIPTOR_HANDLE fontCpu = srvHeap->GetCPUDescriptorHandleForHeapStart();
        D3D12_GPU_DESCRIPTOR_HANDLE fontGpu = srvHeap->GetGPUDescriptorHandleForHeapStart();
        
        // Initialize Platform Backend (GLFW)
        ImGui_ImplGlfw_InitForOther(window, true);

        // Initialize Renderer Backend (DX12)
        if (!ImGui_ImplDX12_Init(
            device,
            2, 
            DXGI_FORMAT_R8G8B8A8_UNORM,
            srvHeap,
            fontCpu,
            fontGpu
        ))
        {
            VG_CORE_ERROR("Failed to initialize ImGui DX12 Backend! ImGui_ImplDX12_Init returned false.");
            return;
        }

        // Explicitly build atlas to ensure TexIsBuilt is true
        unsigned char* pixels;
        int width, height;
        ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

        if (!ImGui_ImplDX12_CreateDeviceObjects())
        {
            VG_CORE_ERROR("Failed to create ImGui DX12 Device Objects! Check if d3dcompiler_47.dll is present.");
            return;
        }
        
        m_IsInitialized = true;
        VG_CORE_INFO("DX12ImGuiBackend: Initialization Successful.");
    }

    void DX12ImGuiBackend::Shutdown()
    {
        if (m_IsInitialized)
        {
            if (m_Context) m_Context->WaitForIdle();
            
            ImGui_ImplDX12_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            m_IsInitialized = false;
        }
    }

    void DX12ImGuiBackend::NewFrame()
    {
        if (!m_IsInitialized) return;

        ImGui_ImplDX12_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        
        // Reset SRV allocator for current frame (Linear Ring or Frame Reset)
        // Since we re-register textures every frame in ViewportPanel, we can reset index
        m_CurrentSrvIndex = 1;
        m_TextureCache.clear();
    }

    void DX12ImGuiBackend::Render(ImDrawData* drawData)
    {
        if (!m_IsInitialized) return;
        
        auto* cmdList = m_Context->GetCommandList();
        if (!cmdList) return;

        // Set Descriptor Heap (Crucial for ImGui)
        ID3D12DescriptorHeap* heaps[] = { m_Context->GetSRVHeap() };
        cmdList->SetDescriptorHeaps(1, heaps);

        ImGui_ImplDX12_RenderDrawData(drawData, cmdList);
    }

    ImTextureID DX12ImGuiBackend::RegisterTexture(nvrhi::TextureHandle texture)
    {
        if (!texture) return 0;
        
        // Check frame cache
        auto it = m_TextureCache.find(texture.Get());
        if (it != m_TextureCache.end()) return it->second;

        if (m_CurrentSrvIndex >= 1024)
        {
            VG_CORE_WARN("DX12 ImGui SRV Heap Overflow!");
            return 0;
        }

        // Get Native Resource
        auto* nativeRes = (ID3D12Resource*)texture->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
        if (!nativeRes)
        {
             // Try fallback? No.
             return 0;
        }

        auto* device = m_Context->GetD3D12Device();
        auto* srvHeap = m_Context->GetSRVHeap();
        
        D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = srvHeap->GetCPUDescriptorHandleForHeapStart();
        D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = srvHeap->GetGPUDescriptorHandleForHeapStart();
        
        cpuHandle.ptr += m_CurrentSrvIndex * m_SrvDescriptorSize;
        gpuHandle.ptr += m_CurrentSrvIndex * m_SrvDescriptorSize;
        
        // Create SRV
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = nativeRes->GetDesc().Format;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = nativeRes->GetDesc().MipLevels;
        srvDesc.Texture2D.MostDetailedMip = 0;
        srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;
        
        device->CreateShaderResourceView(nativeRes, &srvDesc, cpuHandle);
        
        m_CurrentSrvIndex++;
        
        ImTextureID id = (ImTextureID)gpuHandle.ptr;
        m_TextureCache[texture.Get()] = id;
        
        return id;
    }
}
