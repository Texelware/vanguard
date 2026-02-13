#pragma once

#include <nvrhi/nvrhi.h>
#include <memory>
#include <glm/glm.hpp>

namespace Vanguard::core
{
    class Renderer
    {
    public:
        Renderer();
        ~Renderer();

        // Initialize with NVRHI device
        void Initialize(nvrhi::IDevice* device, int width, int height);
        
        // Resize render targets
        void Resize(int width, int height);

        // Core rendering flow
        void BeginFrame();
        void EndFrame();
    
        // Get the final rendered texture
        nvrhi::TextureHandle GetOutputTexture() const { return m_ColorTexture; }

    private:
        void CreateResources();

    private:
        nvrhi::IDevice* m_Device = nullptr;
        nvrhi::CommandListHandle m_CommandList;
        
        // Render Targets
        nvrhi::TextureHandle m_ColorTexture;
        nvrhi::FramebufferHandle m_Framebuffer;

        int m_Width = 0;
        int m_Height = 0;

    };
}
