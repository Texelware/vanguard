#pragma once
#include "RenderPipeline.h"
#include <nvrhi/nvrhi.h>

namespace Vanguard::core {

    class HDRenderPipeline : public RenderPipeline {
    public:
        void Initialize(nvrhi::IDevice* device, int width, int height) override;
        void LoadShaders(class AssetManagerSubsystem* assetManager) override;
        void Resize(int width, int height) override;
        void BeginFrame() override;
        void EndFrame() override;
        nvrhi::TextureHandle GetOutputTexture() const override { return m_OutputTexture; }
        
        void Render(const std::vector<DrawCommand>& drawQueue) override;

    private: 
        void CreateResources();

    private:
        nvrhi::IDevice* m_Device = nullptr;
        nvrhi::CommandListHandle m_CommandList;
        nvrhi::TextureHandle m_OutputTexture;
        nvrhi::FramebufferHandle m_Framebuffer;
        int m_Width = 0;
        int m_Height = 0;
    };

}
