#include "Vanguard/Core/HDRenderPipeline.h"
#include <nvrhi/utils.h>
#include "Vanguard/Core/Log.h"

namespace Vanguard::core {

    void HDRenderPipeline::Initialize(nvrhi::IDevice* device, int width, int height)
    {
        m_Device = device;
        m_Width = width;
        m_Height = height;

        if (!m_Device)
        {
            VG_CORE_ERROR("HDRenderPipeline: Invalid device passed to Initialize!");
            return;
        }

        m_CommandList = m_Device->createCommandList();
        CreateResources();

        VG_CORE_INFO("HDRenderPipeline initialized with resolution: {}x{}", width, height);
    }

    void HDRenderPipeline::LoadShaders(class AssetManagerSubsystem* assetManager)
    {
        // TODO: HD pipeline shader loading
        VG_CORE_INFO("HDRenderPipeline::LoadShaders: not yet implemented.");
    }


    void HDRenderPipeline::CreateResources()
    {
        m_Framebuffer = nullptr;
        m_OutputTexture = nullptr;

        if (m_Width <= 0 || m_Height <= 0) return;

        // Create Color Attachment (HDR Format)
        nvrhi::TextureDesc textureDesc;
        textureDesc.width = m_Width;
        textureDesc.height = m_Height;
        textureDesc.format = nvrhi::Format::RGBA16_FLOAT;
        textureDesc.isRenderTarget = true;
        textureDesc.debugName = "SceneColorHDR";
        textureDesc.initialState = nvrhi::ResourceStates::ShaderResource;
        textureDesc.keepInitialState = true;
        textureDesc.clearValue = nvrhi::Color(0.0f, 0.0f, 0.0f, 1.0f); // Pure black clear

        m_OutputTexture = m_Device->createTexture(textureDesc);

        if (!m_OutputTexture)
        {
            VG_CORE_ERROR("HDRenderPipeline: Failed to create output texture!");
            return;
        }

        // Create Framebuffer
        nvrhi::FramebufferDesc framebufferDesc;
        framebufferDesc.addColorAttachment(m_OutputTexture);
        
        m_Framebuffer = m_Device->createFramebuffer(framebufferDesc);

        if (!m_Framebuffer)
        {
            VG_CORE_ERROR("HDRenderPipeline: Failed to create framebuffer!");
        }
        else
        {
            nvrhi::CommandListHandle clearCmdList = m_Device->createCommandList();
            clearCmdList->open();
            nvrhi::utils::ClearColorAttachment(clearCmdList, m_Framebuffer, 0, nvrhi::Color(0.0f, 0.0f, 0.0f, 1.0f));
            clearCmdList->close();
            m_Device->executeCommandList(clearCmdList);
        }
    }

    void HDRenderPipeline::Resize(int width, int height)
    {
        if (m_Width == width && m_Height == height) return;

        if(m_Device) {
            m_Device->waitForIdle();
        }

        m_Width = width;
        m_Height = height;

        // Recreate resources with new size
        CreateResources();
    }

    void HDRenderPipeline::BeginFrame()
    {
        if (!m_CommandList || !m_Framebuffer) return;

        m_CommandList->open();

        // Clear the screen to black
        nvrhi::utils::ClearColorAttachment(m_CommandList, m_Framebuffer, 0, nvrhi::Color(0.0f, 0.0f, 0.0f, 1.0f));
    }


    void HDRenderPipeline::EndFrame()
    {
        if (!m_CommandList) return;

        m_CommandList->close();
        
        // Execute the command list immediately
        m_Device->executeCommandList(m_CommandList);
    }

    void HDRenderPipeline::Render(const std::vector<DrawCommand>& drawQueue)
    {
        if (!m_CommandList || !m_Framebuffer || drawQueue.empty()) return;

        for (const auto& cmd : drawQueue)
        {
            if (!cmd.Mesh) continue;

            auto vertexBuffer = cmd.Mesh->GetVertexBuffer();
            auto indexBuffer = cmd.Mesh->GetIndexBuffer();

            if (!vertexBuffer || !indexBuffer) continue;

            // TODO: HD rendering pipeline logic
            // 1. Bind HDR Graphics Pipeline
            // 2. Bind Vertex/Index buffers
            // 3. Bind Material textures/constants
            // 4. DrawIndexed
        }
    }

}
