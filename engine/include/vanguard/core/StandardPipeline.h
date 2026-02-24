#pragma once
#include "RenderPipeline.h"
#include <nvrhi/nvrhi.h>

namespace Vanguard::core {

    class StandardPipeline : public RenderPipeline {
    public:
        void Initialize(nvrhi::IDevice* device, int width, int height) override;
        void LoadShaders(class AssetManagerSubsystem* assetManager) override;
        void Resize(int width, int height) override;
        void BeginFrame() override;
        void EndFrame() override;
        nvrhi::TextureHandle GetOutputTexture() const override { return m_ColorTexture; }
        
        void Render(const std::vector<DrawCommand>& drawQueue) override;

    private:
        void CreateResources();

    private:
        nvrhi::IDevice* m_Device = nullptr;
        nvrhi::CommandListHandle m_CommandList;
        nvrhi::TextureHandle m_ColorTexture;
        nvrhi::TextureHandle m_DepthTexture;
        nvrhi::FramebufferHandle m_Framebuffer;
        int m_Width = 0;
        int m_Height = 0;

        // Render Pipeline State
        nvrhi::ShaderHandle m_VertexShader;
        nvrhi::ShaderHandle m_PixelShader;
        nvrhi::InputLayoutHandle m_InputLayout;
        nvrhi::GraphicsPipelineHandle m_Pipeline;
        nvrhi::BindingLayoutHandle m_BindingLayout;
        nvrhi::BufferHandle m_ConstantBuffer;

        // Texture support
        nvrhi::TextureHandle  m_DefaultWhiteTexture;
        nvrhi::SamplerHandle  m_LinearSampler;
    };

}
