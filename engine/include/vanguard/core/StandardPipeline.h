#pragma once
#include "RenderPipeline.h"
#include <nvrhi/nvrhi.h>
#include <string>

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

        /**
         * @brief Read the entity ID at pixel (x,y) from the picking render target.
         *        Called AFTER EndFrame() when the GPU work is done.
         */
        int ReadPixelEntityID(int x, int y) override;

    private:
        void CreateResources();
        void CreateEntityIDResources();
        void CreateShadowResources();

        /**
         * @brief Process an HDRI equirectangular map into IBL cubemaps via compute shaders.
         *        Called lazily when the skylight HDRI path changes.
         */
        void ProcessHDRI(class AssetManagerSubsystem* assetManager);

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

        // Light data constant buffer (b1)
        nvrhi::BufferHandle   m_LightConstantBuffer;

        // ─── Shadow Map Pass (Directional) ───
        static constexpr int SHADOW_MAP_SIZE = 2048;
        nvrhi::TextureHandle          m_ShadowMapTexture;        // D32 depth-only
        nvrhi::FramebufferHandle      m_ShadowMapFramebuffer;    // depth-only FB
        nvrhi::ShaderHandle           m_ShadowVertexShader;
        nvrhi::InputLayoutHandle      m_ShadowInputLayout;
        nvrhi::GraphicsPipelineHandle m_ShadowPipeline;
        nvrhi::BindingLayoutHandle    m_ShadowBindingLayout;
        nvrhi::BufferHandle           m_ShadowConstantBuffer;    // b0: lightViewProj + worldMatrix
        nvrhi::SamplerHandle          m_ShadowComparisonSampler; // for PCF in main pass

        // ─── Shadow Map Pass (Spot Light) ───
        static constexpr int SPOT_SHADOW_MAP_SIZE = 2048;
        nvrhi::TextureHandle          m_SpotShadowMapTexture;    // D32 depth-only
        nvrhi::FramebufferHandle      m_SpotShadowMapFramebuffer;
        nvrhi::GraphicsPipelineHandle m_SpotShadowPipeline;      // back-face cull for spot lights

        // ─── Entity ID Picking Pass ───
        nvrhi::TextureHandle          m_EntityIDTexture;       // R32_SINT render target
        nvrhi::TextureHandle          m_EntityIDDepthTexture;  // Shared depth for picking pass
        nvrhi::FramebufferHandle      m_EntityIDFramebuffer;
        nvrhi::ShaderHandle           m_EntityIDVertexShader;
        nvrhi::ShaderHandle           m_EntityIDPixelShader;
        nvrhi::InputLayoutHandle      m_EntityIDInputLayout;
        nvrhi::GraphicsPipelineHandle m_EntityIDPipeline;
        nvrhi::BindingLayoutHandle    m_EntityIDBindingLayout;
        nvrhi::BufferHandle           m_EntityIDConstantBuffer;
        nvrhi::StagingTextureHandle   m_EntityIDStagingTexture; // CPU readback

        // ─── IBL / Skylight Resources ───
        class AssetManagerSubsystem*  m_AssetManager = nullptr; // Cached for lazy HDRI processing
        std::string                   m_CurrentHDRIPath;         // Track which HDRI is loaded

        // Compute shaders
        nvrhi::ShaderHandle           m_EquirectToCubeCS;
        nvrhi::ShaderHandle           m_IrradianceCS;
        nvrhi::ShaderHandle           m_PrefilterCS;
        nvrhi::ShaderHandle           m_BRDFIntegrationCS;

        // IBL textures
        static constexpr int ENV_CUBEMAP_SIZE    = 512;
        static constexpr int IRRADIANCE_MAP_SIZE = 32;
        static constexpr int PREFILTER_MAP_SIZE  = 128;
        static constexpr int PREFILTER_MIP_LEVELS = 5;
        static constexpr int BRDF_LUT_SIZE       = 512;

        nvrhi::TextureHandle          m_EnvCubemap;          // Environment cubemap (6-face, RGBA16F)
        nvrhi::TextureHandle          m_IrradianceMap;       // Diffuse irradiance cubemap (6-face, RGBA16F)
        nvrhi::TextureHandle          m_PrefilteredMap;      // Specular prefiltered cubemap (6-face, mipmapped RGBA16F)
        nvrhi::TextureHandle          m_BRDFLut;             // 2D BRDF integration LUT (RG16F)
        bool                          m_BRDFLutGenerated = false;  // Generate once

        // 1×1 black cubemap fallback (when no skylight is active)
        nvrhi::TextureHandle          m_DefaultBlackCubemap;
        nvrhi::TextureHandle          m_DefaultBRDFLut;       // 1x1 fallback BRDF

        // Compute pipeline resources
        nvrhi::BufferHandle           m_IBLConstantBuffer;
        nvrhi::BindingLayoutHandle    m_EquirectToCubeBindingLayout;
        nvrhi::BindingLayoutHandle    m_IrradianceBindingLayout;
        nvrhi::BindingLayoutHandle    m_PrefilterBindingLayout;
        nvrhi::BindingLayoutHandle    m_BRDFBindingLayout;
        nvrhi::ComputePipelineHandle  m_EquirectToCubePipeline;
        nvrhi::ComputePipelineHandle  m_IrradiancePipeline;
        nvrhi::ComputePipelineHandle  m_PrefilterPipeline;
        nvrhi::ComputePipelineHandle  m_BRDFPipeline;
        nvrhi::SamplerHandle          m_IBLLinearClampSampler;

        bool m_IBLShadersLoaded = false;

        // ─── Skybox Draw Pass ───
        nvrhi::ShaderHandle           m_SkyboxVertexShader;
        nvrhi::ShaderHandle           m_SkyboxPixelShader;
        nvrhi::InputLayoutHandle      m_SkyboxInputLayout;
        nvrhi::GraphicsPipelineHandle m_SkyboxPipeline;
        nvrhi::BindingLayoutHandle    m_SkyboxBindingLayout;
        nvrhi::BufferHandle           m_SkyboxConstantBuffer;  // b0: view-proj (no translation)
        nvrhi::BufferHandle           m_SkyboxParamsBuffer;    // b1: intensity + exposure
        nvrhi::BufferHandle           m_SkyboxVertexBuffer;    // unit cube 36-verts
    };

}
