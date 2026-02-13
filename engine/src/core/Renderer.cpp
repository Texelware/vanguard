#include "Vanguard/Core/Renderer.h"
#include <nvrhi/utils.h>
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/FileSystem.h"
#include <fstream>
#include <vector>
#include <glm/gtc/matrix_transform.hpp>
#include <filesystem>

namespace Vanguard::core
{


    Renderer::Renderer() = default;

    Renderer::~Renderer()
    {
        m_Framebuffer = nullptr;
        m_ColorTexture = nullptr;
        m_CommandList = nullptr;
        m_Device = nullptr;
        

    }

    void Renderer::Initialize(nvrhi::IDevice* device, int width, int height)
    {
        m_Device = device;
        m_Width = width;
        m_Height = height;

        if (!m_Device)
        {
            VG_CORE_ERROR("Renderer: Invalid device passed to Initialize!");
            return;
        }

        m_CommandList = m_Device->createCommandList();
        CreateResources();


        VG_CORE_INFO("Renderer initialized with resolution: {}x{}", width, height);
    }

    void Renderer::CreateResources()
    {
        m_Framebuffer = nullptr;
        m_ColorTexture = nullptr;

        if (m_Width <= 0 || m_Height <= 0) return;

        // Create Color Attachment
        nvrhi::TextureDesc textureDesc;
        textureDesc.width = m_Width;
        textureDesc.height = m_Height;
        textureDesc.format = nvrhi::Format::RGBA8_UNORM;
        textureDesc.isRenderTarget = true;
        textureDesc.debugName = "SceneColor";
        textureDesc.initialState = nvrhi::ResourceStates::ShaderResource;
        textureDesc.keepInitialState = true;
        textureDesc.clearValue = nvrhi::Color(0.1f, 0.1f, 0.1f, 1.0f);

        m_ColorTexture = m_Device->createTexture(textureDesc);

        if (!m_ColorTexture)
        {
            VG_CORE_ERROR("Renderer: Failed to create color texture!");
            return;
        }

        // Create Framebuffer
        nvrhi::FramebufferDesc framebufferDesc;
        framebufferDesc.addColorAttachment(m_ColorTexture);
        
        m_Framebuffer = m_Device->createFramebuffer(framebufferDesc);

        if (!m_Framebuffer)
        {
            VG_CORE_ERROR("Renderer: Failed to create framebuffer!");
        }
        else
        {
            
            nvrhi::CommandListHandle clearCmdList = m_Device->createCommandList();
            clearCmdList->open();
            nvrhi::utils::ClearColorAttachment(clearCmdList, m_Framebuffer, 0, nvrhi::Color(0.2f, 0.2f, 0.2f, 1.0f));
            clearCmdList->close();
            m_Device->executeCommandList(clearCmdList);
        }
    }

    void Renderer::Resize(int width, int height)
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

    void Renderer::BeginFrame()
    {
        if (!m_CommandList || !m_Framebuffer) return;

        m_CommandList->open();

        // Clear the screen to a dark grey
        nvrhi::utils::ClearColorAttachment(m_CommandList, m_Framebuffer, 0, nvrhi::Color(0.2f, 0.2f, 0.2f, 1.0f));
    }


    void Renderer::EndFrame()
    {
        if (!m_CommandList) return;

        m_CommandList->close();
        
        // Execute the command list immediately
        m_Device->executeCommandList(m_CommandList);
    }
}
