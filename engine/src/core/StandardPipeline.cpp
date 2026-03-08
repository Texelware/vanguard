#include "Vanguard/Core/StandardPipeline.h"
#include <nvrhi/utils.h>
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Assets/Shader.h"
#include "Vanguard/Core/Assets/Material.h"
#include "Vanguard/Core/Assets/Texture.h"
#include "Vanguard/Core/Engine.h"
#include "Vanguard/Platform/FileSystem.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Vanguard::core {

    void StandardPipeline::Initialize(nvrhi::IDevice* device, int width, int height)
    {
        m_Device = device;
        m_Width = width;
        m_Height = height;

        if (!m_Device)
        {
            VG_CORE_ERROR("StandardPipeline: Invalid device passed to Initialize!");
            return;
        }

        m_CommandList = m_Device->createCommandList();
        CreateResources();

        // Create Constant Buffer (device-only, no shaders needed)
        // Layout: projView(64) + worldMatrix(64) + materialColor(16) + lightViewProj(64) + shadowParams(16)
        //       + spotLightViewProj(64) + spotShadowParams(16) = 304 bytes
        nvrhi::BufferDesc constantBufferDesc;
        constantBufferDesc.isConstantBuffer = true;
        constantBufferDesc.byteSize = sizeof(glm::mat4) * 4 + sizeof(glm::vec4) * 3; // see layout above
        constantBufferDesc.isVolatile = true;
        constantBufferDesc.debugName = "StandardPipeline_Constants";
        m_ConstantBuffer = m_Device->createBuffer(constantBufferDesc);

        // ─── Light Constant Buffer (b1) ───
        // Layout: LightData[MAX_LIGHTS] + activeLightCount(int) + pad(12)
        // NOTE: LightData on GPU is just the first 4 vec4s (not the CPU-side LightViewProj/CastShadows)
        {
            // GPU-side light struct is 4 × vec4 = 64 bytes per light
            const size_t gpuLightSize = sizeof(glm::vec4) * 4;
            nvrhi::BufferDesc lightCBDesc;
            lightCBDesc.isConstantBuffer = true;
            lightCBDesc.byteSize = static_cast<uint32_t>(gpuLightSize * MAX_LIGHTS + sizeof(int) * 4); // +16 for count + pad
            lightCBDesc.isVolatile = true;
            lightCBDesc.debugName = "StandardPipeline_Lights";
            m_LightConstantBuffer = m_Device->createBuffer(lightCBDesc);
        }

        // Create Binding Layout (device-only, no shaders needed)
        // Includes directional shadow map (t1), spot shadow map (t2), IBL cubemaps (t3-t5), and samplers
        nvrhi::BindingLayoutDesc bindingLayoutDesc;
        bindingLayoutDesc.visibility = nvrhi::ShaderType::All;
        bindingLayoutDesc.bindings = {
            nvrhi::BindingLayoutItem::VolatileConstantBuffer(0), // b0 — per-object constants
            nvrhi::BindingLayoutItem::VolatileConstantBuffer(1), // b1 — scene lights
            nvrhi::BindingLayoutItem::VolatileConstantBuffer(2), // b2 — skylight params
            nvrhi::BindingLayoutItem::Texture_SRV(0),            // t0 — albedo texture
            nvrhi::BindingLayoutItem::Texture_SRV(1),            // t1 — directional shadow map
            nvrhi::BindingLayoutItem::Texture_SRV(2),            // t2 — spot shadow map
            nvrhi::BindingLayoutItem::Texture_SRV(3),            // t3 — irradiance cubemap (IBL)
            nvrhi::BindingLayoutItem::Texture_SRV(4),            // t4 — prefiltered env cubemap (IBL)
            nvrhi::BindingLayoutItem::Texture_SRV(5),            // t5 — BRDF LUT (IBL)
            nvrhi::BindingLayoutItem::Sampler(0),                // s0 — linear wrap sampler
            nvrhi::BindingLayoutItem::Sampler(1),                // s1 — shadow comparison sampler
            nvrhi::BindingLayoutItem::Sampler(2)                 // s2 — linear clamp sampler (IBL)
        };
        m_BindingLayout = m_Device->createBindingLayout(bindingLayoutDesc);

        // --- Default 1×1 white texture (fallback when mesh has no texture) ---
        {
            nvrhi::TextureDesc whiteDesc;
            whiteDesc.width  = 1;
            whiteDesc.height = 1;
            whiteDesc.format = nvrhi::Format::RGBA8_UNORM;
            whiteDesc.debugName = "DefaultWhite";
            whiteDesc.initialState  = nvrhi::ResourceStates::ShaderResource;
            whiteDesc.keepInitialState = true;
            m_DefaultWhiteTexture = m_Device->createTexture(whiteDesc);

            uint32_t whitePixel = 0xFFFFFFFF; // RGBA(255,255,255,255)
            nvrhi::CommandListHandle uploadCmd = m_Device->createCommandList();
            uploadCmd->open();
            uploadCmd->writeTexture(m_DefaultWhiteTexture, 0, 0, &whitePixel, sizeof(uint32_t));
            uploadCmd->close();
            m_Device->executeCommandList(uploadCmd);
        }

        // --- Linear sampler ---
        {
            nvrhi::SamplerDesc samplerDesc;
            samplerDesc.setAllFilters(true); // bilinear
            samplerDesc.setAllAddressModes(nvrhi::SamplerAddressMode::Wrap);
            m_LinearSampler = m_Device->createSampler(samplerDesc);
        }

        // --- Shadow comparison sampler (for PCF in main pass) ---
        {
            nvrhi::SamplerDesc shadowSamplerDesc;
            shadowSamplerDesc.setAllFilters(true);
            shadowSamplerDesc.setAllAddressModes(nvrhi::SamplerAddressMode::Border);
            shadowSamplerDesc.setBorderColor(nvrhi::Color(1.0f, 1.0f, 1.0f, 1.0f)); // outside = fully lit
            shadowSamplerDesc.reductionType = nvrhi::SamplerReductionType::Comparison;
            m_ShadowComparisonSampler = m_Device->createSampler(shadowSamplerDesc);
        }

        // --- Linear clamp sampler (for IBL cubemaps) ---
        {
            nvrhi::SamplerDesc iblSamplerDesc;
            iblSamplerDesc.setAllFilters(true);
            iblSamplerDesc.setAllAddressModes(nvrhi::SamplerAddressMode::Clamp);
            m_IBLLinearClampSampler = m_Device->createSampler(iblSamplerDesc);
        }

        // --- Skylight constant buffer (b2) ---
        {
            nvrhi::BufferDesc skylightCBDesc;
            skylightCBDesc.isConstantBuffer = true;
            // intensity(4) + hasSkylight(4) + maxReflectionLod(4) + pad(4) + tint(12) + pad(4) = 32 bytes
            skylightCBDesc.byteSize = 32;
            skylightCBDesc.isVolatile = true;
            skylightCBDesc.debugName = "StandardPipeline_Skylight";
            m_IBLConstantBuffer = m_Device->createBuffer(skylightCBDesc);
        }

        // --- Default 1×1 black cubemap (fallback when no skylight is active) ---
        {
            nvrhi::TextureDesc blackCubeDesc;
            blackCubeDesc.width  = 1;
            blackCubeDesc.height = 1;
            blackCubeDesc.arraySize = 6;
            blackCubeDesc.dimension = nvrhi::TextureDimension::TextureCube;
            blackCubeDesc.format = nvrhi::Format::RGBA16_FLOAT;
            blackCubeDesc.debugName = "DefaultBlackCubemap";
            blackCubeDesc.initialState  = nvrhi::ResourceStates::ShaderResource;
            blackCubeDesc.keepInitialState = true;
            m_DefaultBlackCubemap = m_Device->createTexture(blackCubeDesc);

            // Upload black pixels to all 6 faces
            uint16_t blackPixel[4] = { 0, 0, 0, 0x3C00 }; // half-float RGBA (0,0,0,1)
            nvrhi::CommandListHandle uploadCmd = m_Device->createCommandList();
            uploadCmd->open();
            for (int face = 0; face < 6; face++)
            {
                uploadCmd->writeTexture(m_DefaultBlackCubemap, face, 0, blackPixel, sizeof(blackPixel));
            }
            uploadCmd->close();
            m_Device->executeCommandList(uploadCmd);
        }

        // --- Default 1×1 BRDF LUT fallback ---
        {
            nvrhi::TextureDesc brdfDesc;
            brdfDesc.width  = 1;
            brdfDesc.height = 1;
            brdfDesc.format = nvrhi::Format::RG16_FLOAT;
            brdfDesc.debugName = "DefaultBRDFLut";
            brdfDesc.initialState  = nvrhi::ResourceStates::ShaderResource;
            brdfDesc.keepInitialState = true;
            m_DefaultBRDFLut = m_Device->createTexture(brdfDesc);

            uint16_t brdfPixel[2] = { 0x3C00, 0 }; // half-float (1.0, 0.0)
            nvrhi::CommandListHandle uploadCmd = m_Device->createCommandList();
            uploadCmd->open();
            uploadCmd->writeTexture(m_DefaultBRDFLut, 0, 0, brdfPixel, sizeof(brdfPixel));
            uploadCmd->close();
            m_Device->executeCommandList(uploadCmd);
        }

        // ─── Shadow Map Pass: Constant Buffer + Binding Layout ───
        {
            nvrhi::BufferDesc shadowCBDesc;
            shadowCBDesc.isConstantBuffer = true;
            // lightViewProj(64) + worldMatrix(64) = 128 bytes
            shadowCBDesc.byteSize = sizeof(glm::mat4) * 2;
            shadowCBDesc.isVolatile = true;
            shadowCBDesc.debugName = "Shadow_Constants";
            m_ShadowConstantBuffer = m_Device->createBuffer(shadowCBDesc);

            nvrhi::BindingLayoutDesc shadowBindingDesc;
            shadowBindingDesc.visibility = nvrhi::ShaderType::All;
            shadowBindingDesc.bindings = {
                nvrhi::BindingLayoutItem::VolatileConstantBuffer(0) // b0 only — depth pass
            };
            m_ShadowBindingLayout = m_Device->createBindingLayout(shadowBindingDesc);
        }

        // Create shadow map render target resources
        CreateShadowResources();

        // ─── Entity ID Picking Pass: Constant Buffer + Binding Layout ───
        {
            nvrhi::BufferDesc entityCBDesc;
            entityCBDesc.isConstantBuffer = true;
            // projView(64) + worldMatrix(64) + entityID(4) + pad(12) = 144 bytes (aligned to 16)
            entityCBDesc.byteSize = sizeof(glm::mat4) * 2 + sizeof(int) * 4;
            entityCBDesc.isVolatile = true;
            entityCBDesc.debugName = "EntityID_Constants";
            m_EntityIDConstantBuffer = m_Device->createBuffer(entityCBDesc);

            nvrhi::BindingLayoutDesc entityBindingDesc;
            entityBindingDesc.visibility = nvrhi::ShaderType::All;
            entityBindingDesc.bindings = {
                nvrhi::BindingLayoutItem::VolatileConstantBuffer(0) // b0 only — no textures needed
            };
            m_EntityIDBindingLayout = m_Device->createBindingLayout(entityBindingDesc);
        }

        // Create entity ID render target resources
        CreateEntityIDResources();

        VG_CORE_INFO("StandardPipeline initialized with resolution: {}x{}", width, height);
    }

    void StandardPipeline::LoadShaders(class AssetManagerSubsystem* assetManager)
    {
        if (!assetManager)
        {
            VG_CORE_ERROR("StandardPipeline::LoadShaders: null AssetManagerSubsystem!");
            return;
        }

        // Load Shaders via AssetManager — resolve engine asset paths via FileSystem
        std::string vsPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/Standard_vs.hlsl").string();
        std::string psPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/Standard_ps.hlsl").string();

        VG_CORE_INFO("StandardPipeline: Loading VS from: {}", vsPath);
        VG_CORE_INFO("StandardPipeline: Loading PS from: {}", psPath);

        auto vsAsset = assetManager->LoadAsset<Shader>(vsPath);
        auto psAsset = assetManager->LoadAsset<Shader>(psPath);

        if (vsAsset && psAsset)
        {
            m_VertexShader = vsAsset->GetHandle();
            m_PixelShader = psAsset->GetHandle();
            VG_CORE_INFO("StandardPipeline: Shaders loaded successfully.");
        }
        else
        {
            VG_CORE_ERROR("StandardPipeline: Failed to load shaders! VS={} PS={}", (bool)vsAsset, (bool)psAsset);
            return;
        }

        // Input Layout (must match Vertex struct)
        nvrhi::VertexAttributeDesc attributes[] = {
            nvrhi::VertexAttributeDesc()
                .setName("POSITION")
                .setFormat(nvrhi::Format::RGB32_FLOAT)
                .setOffset(0)
                .setElementStride(sizeof(float) * 8),
            nvrhi::VertexAttributeDesc()
                .setName("NORMAL")
                .setFormat(nvrhi::Format::RGB32_FLOAT)
                .setOffset(sizeof(float) * 3)
                .setElementStride(sizeof(float) * 8),
            nvrhi::VertexAttributeDesc()
                .setName("TEXCOORD")
                .setFormat(nvrhi::Format::RG32_FLOAT)
                .setOffset(sizeof(float) * 6)
                .setElementStride(sizeof(float) * 8)
        };
        m_InputLayout = m_Device->createInputLayout(attributes, 3, m_VertexShader);

        // Create Graphics Pipeline (PSO)
        if (m_VertexShader && m_PixelShader && m_InputLayout && m_Framebuffer)
        {
            nvrhi::GraphicsPipelineDesc pipelineDesc;
            pipelineDesc.VS = m_VertexShader;
            pipelineDesc.PS = m_PixelShader;
            pipelineDesc.inputLayout = m_InputLayout;
            pipelineDesc.bindingLayouts = { m_BindingLayout };
            pipelineDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::Back;
            pipelineDesc.renderState.rasterState.frontCounterClockwise  = true;
            pipelineDesc.renderState.depthStencilState.depthTestEnable  = true;
            pipelineDesc.renderState.depthStencilState.depthWriteEnable = true;
            pipelineDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::Less;

            m_Pipeline = m_Device->createGraphicsPipeline(pipelineDesc, m_Framebuffer);

            if (m_Pipeline)
                VG_CORE_INFO("StandardPipeline: Graphics pipeline (PSO) created successfully!");
            else
                VG_CORE_ERROR("StandardPipeline: Failed to create graphics pipeline!");
        }
        else
        {
            VG_CORE_ERROR("StandardPipeline: Missing resources for PSO. VS={} PS={} IL={} FB={}",
                (bool)m_VertexShader, (bool)m_PixelShader, (bool)m_InputLayout, (bool)m_Framebuffer);
        }

        // ─── Shadow Map Shaders + PSO ───
        {
            std::string shadowVSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/Shadow_vs.hlsl").string();
            VG_CORE_INFO("StandardPipeline: Loading Shadow VS from: {}", shadowVSPath);

            auto shadowVS = assetManager->LoadAsset<Shader>(shadowVSPath);

            if (shadowVS)
            {
                m_ShadowVertexShader = shadowVS->GetHandle();

                // Input layout for shadow pass (same vertex format)
                m_ShadowInputLayout = m_Device->createInputLayout(attributes, 3, m_ShadowVertexShader);

                if (m_ShadowMapFramebuffer && m_ShadowInputLayout)
                {
                    nvrhi::GraphicsPipelineDesc shadowPipelineDesc;
                    shadowPipelineDesc.VS = m_ShadowVertexShader;
                    shadowPipelineDesc.PS = nullptr; // No pixel shader — depth-only
                    shadowPipelineDesc.inputLayout = m_ShadowInputLayout;
                    shadowPipelineDesc.bindingLayouts = { m_ShadowBindingLayout };
                    shadowPipelineDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::Front; // front-face culling reduces peter-panning
                    shadowPipelineDesc.renderState.rasterState.frontCounterClockwise  = true;
                    shadowPipelineDesc.renderState.rasterState.depthBias              = 1000;
                    shadowPipelineDesc.renderState.rasterState.slopeScaledDepthBias   = 1.5f;
                    shadowPipelineDesc.renderState.depthStencilState.depthTestEnable  = true;
                    shadowPipelineDesc.renderState.depthStencilState.depthWriteEnable = true;
                    shadowPipelineDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::Less;

                    m_ShadowPipeline = m_Device->createGraphicsPipeline(shadowPipelineDesc, m_ShadowMapFramebuffer);

                    if (m_ShadowPipeline)
                        VG_CORE_INFO("StandardPipeline: Directional shadow map PSO created successfully!");
                    else
                        VG_CORE_ERROR("StandardPipeline: Failed to create directional shadow map PSO!");

                    // ─── Spot Shadow PSO (same shader, different framebuffer) ───
                    if (m_SpotShadowMapFramebuffer)
                    {
                        nvrhi::GraphicsPipelineDesc spotShadowPipelineDesc;
                        spotShadowPipelineDesc.VS = m_ShadowVertexShader;
                        spotShadowPipelineDesc.PS = nullptr;
                        spotShadowPipelineDesc.inputLayout = m_ShadowInputLayout;
                        spotShadowPipelineDesc.bindingLayouts = { m_ShadowBindingLayout };
                        spotShadowPipelineDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::Front; // front-face culling like directional
                        spotShadowPipelineDesc.renderState.rasterState.frontCounterClockwise  = true;
                        spotShadowPipelineDesc.renderState.rasterState.depthBias              = 100;  // lower bias for perspective
                        spotShadowPipelineDesc.renderState.rasterState.slopeScaledDepthBias   = 2.0f;
                        spotShadowPipelineDesc.renderState.depthStencilState.depthTestEnable  = true;
                        spotShadowPipelineDesc.renderState.depthStencilState.depthWriteEnable = true;
                        spotShadowPipelineDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::Less;

                        m_SpotShadowPipeline = m_Device->createGraphicsPipeline(spotShadowPipelineDesc, m_SpotShadowMapFramebuffer);

                        if (m_SpotShadowPipeline)
                            VG_CORE_INFO("StandardPipeline: Spot shadow map PSO created successfully!");
                        else
                            VG_CORE_ERROR("StandardPipeline: Failed to create spot shadow map PSO!");
                    }
                }
            }
            else
            {
                VG_CORE_WARN("StandardPipeline: Shadow shader not found — shadows will be disabled.");
            }
        }

        // ─── Entity ID Picking Shaders + PSO ───
        {
            std::string entityVSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/EntityID_vs.hlsl").string();
            std::string entityPSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/EntityID_ps.hlsl").string();

            VG_CORE_INFO("StandardPipeline: Loading EntityID VS from: {}", entityVSPath);
            VG_CORE_INFO("StandardPipeline: Loading EntityID PS from: {}", entityPSPath);

            auto entityVS = assetManager->LoadAsset<Shader>(entityVSPath);
            auto entityPS = assetManager->LoadAsset<Shader>(entityPSPath);

            if (entityVS && entityPS)
            {
                m_EntityIDVertexShader = entityVS->GetHandle();
                m_EntityIDPixelShader  = entityPS->GetHandle();

                // Input layout for entity ID pass (same vertex format)
                m_EntityIDInputLayout = m_Device->createInputLayout(attributes, 3, m_EntityIDVertexShader);

                if (m_EntityIDFramebuffer && m_EntityIDInputLayout)
                {
                    nvrhi::GraphicsPipelineDesc entityPipelineDesc;
                    entityPipelineDesc.VS = m_EntityIDVertexShader;
                    entityPipelineDesc.PS = m_EntityIDPixelShader;
                    entityPipelineDesc.inputLayout = m_EntityIDInputLayout;
                    entityPipelineDesc.bindingLayouts = { m_EntityIDBindingLayout };
                    entityPipelineDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::Back;
                    entityPipelineDesc.renderState.rasterState.frontCounterClockwise  = true;
                    entityPipelineDesc.renderState.depthStencilState.depthTestEnable  = true;
                    entityPipelineDesc.renderState.depthStencilState.depthWriteEnable = true;
                    entityPipelineDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::Less;

                    m_EntityIDPipeline = m_Device->createGraphicsPipeline(entityPipelineDesc, m_EntityIDFramebuffer);

                    if (m_EntityIDPipeline)
                        VG_CORE_INFO("StandardPipeline: Entity ID picking PSO created successfully!");
                    else
                        VG_CORE_ERROR("StandardPipeline: Failed to create Entity ID picking PSO!");
                }
            }
            else
            {
                VG_CORE_WARN("StandardPipeline: Entity ID shaders not found — picking will be disabled. VS={} PS={}", (bool)entityVS, (bool)entityPS);
            }
        }

        // ─── IBL Compute Shaders ───
        m_AssetManager = assetManager;
        {
            std::string equirectCSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/EquirectToCube_cs.hlsl").string();
            std::string irradianceCSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/IrradianceConvolution_cs.hlsl").string();
            std::string prefilterCSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/PrefilterEnv_cs.hlsl").string();
            std::string brdfCSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/BRDFIntegration_cs.hlsl").string();

            auto equirectCS   = assetManager->LoadAsset<Shader>(equirectCSPath);
            auto irradianceCS = assetManager->LoadAsset<Shader>(irradianceCSPath);
            auto prefilterCS  = assetManager->LoadAsset<Shader>(prefilterCSPath);
            auto brdfCS       = assetManager->LoadAsset<Shader>(brdfCSPath);

            if (equirectCS && irradianceCS && prefilterCS && brdfCS)
            {
                m_EquirectToCubeCS   = equirectCS->GetHandle();
                m_IrradianceCS       = irradianceCS->GetHandle();
                m_PrefilterCS        = prefilterCS->GetHandle();
                m_BRDFIntegrationCS  = brdfCS->GetHandle();

                VG_CORE_INFO("StandardPipeline: IBL compute shaders loaded successfully.");

                // IBL constant buffer for compute dispatches
                nvrhi::BufferDesc iblCBDesc;
                iblCBDesc.isConstantBuffer = true;
                iblCBDesc.byteSize = 16; // FaceIndex(4) + Size(4) + Roughness(4) + pad(4)
                iblCBDesc.isVolatile = true;
                iblCBDesc.debugName = "IBL_Compute_Constants";
                // Reuse m_IBLConstantBuffer for compute passes if different size needed
                // Actually, let's make a dedicated one for compute dispatches
                nvrhi::BufferHandle iblComputeCB = m_Device->createBuffer(iblCBDesc);

                // ─── Equirect to Cube Binding Layout + Pipeline ───
                {
                    nvrhi::BindingLayoutDesc desc;
                    desc.visibility = nvrhi::ShaderType::Compute;
                    desc.bindings = {
                        nvrhi::BindingLayoutItem::VolatileConstantBuffer(0),
                        nvrhi::BindingLayoutItem::Texture_SRV(0),
                        nvrhi::BindingLayoutItem::Sampler(0),
                        nvrhi::BindingLayoutItem::Texture_UAV(0)
                    };
                    m_EquirectToCubeBindingLayout = m_Device->createBindingLayout(desc);

                    nvrhi::ComputePipelineDesc pipeDesc;
                    pipeDesc.CS = m_EquirectToCubeCS;
                    pipeDesc.bindingLayouts = { m_EquirectToCubeBindingLayout };
                    m_EquirectToCubePipeline = m_Device->createComputePipeline(pipeDesc);
                }

                // ─── Irradiance Convolution Binding Layout + Pipeline ───
                {
                    nvrhi::BindingLayoutDesc desc;
                    desc.visibility = nvrhi::ShaderType::Compute;
                    desc.bindings = {
                        nvrhi::BindingLayoutItem::VolatileConstantBuffer(0),
                        nvrhi::BindingLayoutItem::Texture_SRV(0),
                        nvrhi::BindingLayoutItem::Sampler(0),
                        nvrhi::BindingLayoutItem::Texture_UAV(0)
                    };
                    m_IrradianceBindingLayout = m_Device->createBindingLayout(desc);

                    nvrhi::ComputePipelineDesc pipeDesc;
                    pipeDesc.CS = m_IrradianceCS;
                    pipeDesc.bindingLayouts = { m_IrradianceBindingLayout };
                    m_IrradiancePipeline = m_Device->createComputePipeline(pipeDesc);
                }

                // ─── Prefilter Binding Layout + Pipeline ───
                {
                    nvrhi::BindingLayoutDesc desc;
                    desc.visibility = nvrhi::ShaderType::Compute;
                    desc.bindings = {
                        nvrhi::BindingLayoutItem::VolatileConstantBuffer(0),
                        nvrhi::BindingLayoutItem::Texture_SRV(0),
                        nvrhi::BindingLayoutItem::Sampler(0),
                        nvrhi::BindingLayoutItem::Texture_UAV(0)
                    };
                    m_PrefilterBindingLayout = m_Device->createBindingLayout(desc);

                    nvrhi::ComputePipelineDesc pipeDesc;
                    pipeDesc.CS = m_PrefilterCS;
                    pipeDesc.bindingLayouts = { m_PrefilterBindingLayout };
                    m_PrefilterPipeline = m_Device->createComputePipeline(pipeDesc);
                }

                // ─── BRDF Integration Binding Layout + Pipeline ───
                {
                    nvrhi::BindingLayoutDesc desc;
                    desc.visibility = nvrhi::ShaderType::Compute;
                    desc.bindings = {
                        nvrhi::BindingLayoutItem::VolatileConstantBuffer(0),
                        nvrhi::BindingLayoutItem::Texture_UAV(0)
                    };
                    m_BRDFBindingLayout = m_Device->createBindingLayout(desc);

                    nvrhi::ComputePipelineDesc pipeDesc;
                    pipeDesc.CS = m_BRDFIntegrationCS;
                    pipeDesc.bindingLayouts = { m_BRDFBindingLayout };
                    m_BRDFPipeline = m_Device->createComputePipeline(pipeDesc);
                }

                m_IBLShadersLoaded = true;
            }
            else
            {
                VG_CORE_WARN("StandardPipeline: IBL compute shaders not found — skylight will be disabled.");
            }
        }

        // ─── Skybox Draw Shaders ───
        {
            std::string skyboxVSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/Skybox_vs.hlsl").string();
            std::string skyboxPSPath = platform::FileSystem::Get().GetEngineAssetPath("shaders/Skybox_ps.hlsl").string();

            auto skyboxVS = assetManager->LoadAsset<Shader>(skyboxVSPath);
            auto skyboxPS = assetManager->LoadAsset<Shader>(skyboxPSPath);

            if (skyboxVS && skyboxPS)
            {
                m_SkyboxVertexShader = skyboxVS->GetHandle();
                m_SkyboxPixelShader  = skyboxPS->GetHandle();

                // --- Input layout: float3 POSITION ---
                nvrhi::VertexAttributeDesc attr;
                attr.name = "POSITION";
                attr.format = nvrhi::Format::RGB32_FLOAT;
                attr.offset = 0;
                attr.elementStride = sizeof(float) * 3;
                attr.bufferIndex = 0;
                attr.isInstanced = false;
                m_SkyboxInputLayout = m_Device->createInputLayout(&attr, 1, m_SkyboxVertexShader);

                // --- Binding layout: b0 (VP), b1 (params), t0 (envCubemap), s0 (iblSampler) ---
                nvrhi::BindingLayoutDesc blDesc;
                blDesc.visibility = nvrhi::ShaderType::All;
                blDesc.bindings = {
                    nvrhi::BindingLayoutItem::VolatileConstantBuffer(0), // b0: viewProj
                    nvrhi::BindingLayoutItem::VolatileConstantBuffer(1), // b1: intensity/exposure
                    nvrhi::BindingLayoutItem::Texture_SRV(0),            // t0: env cubemap
                    nvrhi::BindingLayoutItem::Sampler(0)                 // s0: ibl sampler
                };
                m_SkyboxBindingLayout = m_Device->createBindingLayout(blDesc);

                // --- Constant buffers ---
                {
                    nvrhi::BufferDesc cbDesc;
                    cbDesc.isConstantBuffer = true;
                    cbDesc.byteSize = sizeof(float) * 16; // 4x4 matrix
                    cbDesc.isVolatile = true;
                    cbDesc.debugName = "SkyboxVP";
                    m_SkyboxConstantBuffer = m_Device->createBuffer(cbDesc);
                }
                {
                    nvrhi::BufferDesc cbDesc;
                    cbDesc.isConstantBuffer = true;
                    cbDesc.byteSize = sizeof(float) * 4; // intensity + exposure + 2 pad
                    cbDesc.isVolatile = true;
                    cbDesc.debugName = "SkyboxParams";
                    m_SkyboxParamsBuffer = m_Device->createBuffer(cbDesc);
                }

                // --- Unit cube vertices (36 triangles, CCW winding, viewed from inside) ---
                // Each face has 2 triangles × 3 verts. Positions are in [-1, 1].
                static const float cubeVerts[] = {
                    // +X face
                     1,-1,-1,  1,-1, 1,  1, 1, 1,   1, 1, 1,  1, 1,-1,  1,-1,-1,
                    // -X face
                    -1,-1, 1, -1,-1,-1, -1, 1,-1,  -1, 1,-1, -1, 1, 1, -1,-1, 1,
                    // +Y face
                    -1, 1,-1,  1, 1,-1,  1, 1, 1,   1, 1, 1, -1, 1, 1, -1, 1,-1,
                    // -Y face
                    -1,-1, 1,  1,-1, 1,  1,-1,-1,   1,-1,-1, -1,-1,-1, -1,-1, 1,
                    // +Z face
                    -1,-1, 1, -1, 1, 1,  1, 1, 1,   1, 1, 1,  1,-1, 1, -1,-1, 1,
                    // -Z face
                     1,-1,-1,  1, 1,-1, -1, 1,-1,  -1, 1,-1, -1,-1,-1,  1,-1,-1
                };

                nvrhi::BufferDesc vbDesc;
                vbDesc.byteSize = sizeof(cubeVerts);
                vbDesc.isVertexBuffer = true;
                vbDesc.debugName = "SkyboxCube";
                vbDesc.initialState = nvrhi::ResourceStates::VertexBuffer;
                vbDesc.keepInitialState = true;
                m_SkyboxVertexBuffer = m_Device->createBuffer(vbDesc);

                // Upload cube verts
                nvrhi::CommandListHandle uploadCmd = m_Device->createCommandList();
                uploadCmd->open();
                uploadCmd->writeBuffer(m_SkyboxVertexBuffer, cubeVerts, sizeof(cubeVerts));
                uploadCmd->close();
                m_Device->executeCommandList(uploadCmd);

                // --- Graphics pipeline (no depth write, depth-test LEQUAL) ---
                nvrhi::GraphicsPipelineDesc psoDesc;
                psoDesc.VS = m_SkyboxVertexShader;
                psoDesc.PS = m_SkyboxPixelShader;
                psoDesc.inputLayout = m_SkyboxInputLayout;
                psoDesc.bindingLayouts = { m_SkyboxBindingLayout };

                // Depth: test enabled (LEQUAL so skybox passes at depth = 1.0), write disabled
                psoDesc.renderState.depthStencilState.depthTestEnable  = true;
                psoDesc.renderState.depthStencilState.depthWriteEnable = false;
                psoDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::LessOrEqual;

                // No backface culling — we're inside the cube
                psoDesc.renderState.rasterState.cullMode = nvrhi::RasterCullMode::None;

                psoDesc.renderState.blendState.targets[0].blendEnable = false;

                m_SkyboxPipeline = m_Device->createGraphicsPipeline(psoDesc, m_Framebuffer);

                if (m_SkyboxPipeline)
                    VG_CORE_INFO("StandardPipeline: Skybox PSO created successfully.");
                else
                    VG_CORE_ERROR("StandardPipeline: Failed to create Skybox PSO.");
            }
            else
            {
                VG_CORE_WARN("StandardPipeline: Skybox shaders not found — sky background disabled.");
            }
        }
    }

    void StandardPipeline::ProcessHDRI(AssetManagerSubsystem* assetManager)
    {
        if (!m_IBLShadersLoaded || !assetManager || !m_Device) return;

        const auto& skylightData = m_SkylightData;
        if (!skylightData.IsValid || skylightData.HDRIPath.empty()) return;
        if (skylightData.HDRIPath == m_CurrentHDRIPath) return; // Already processed

        VG_CORE_INFO("StandardPipeline: Processing HDRI '{}'...", skylightData.HDRIPath);

        // Load the equirectangular HDR as a 2D RGBA32F texture
        auto hdrTexture = assetManager->LoadAsset<Texture>(skylightData.HDRIPath);
        if (!hdrTexture || !hdrTexture->GetHandle())
        {
            VG_CORE_ERROR("StandardPipeline: Failed to load HDRI texture: {}", skylightData.HDRIPath);
            return;
        }

        nvrhi::TextureHandle equirectHandle = hdrTexture->GetHandle();

        // ─── Create cubemap textures ───
        // Environment cubemap (for prefilter source)
        {
            nvrhi::TextureDesc desc;
            desc.width  = ENV_CUBEMAP_SIZE;
            desc.height = ENV_CUBEMAP_SIZE;
            desc.arraySize = 6;
            desc.dimension = nvrhi::TextureDimension::TextureCube;
            desc.format = nvrhi::Format::RGBA16_FLOAT;
            desc.debugName = "EnvCubemap";
            desc.initialState  = nvrhi::ResourceStates::UnorderedAccess;
            desc.keepInitialState = true;
            desc.isUAV = true;
            m_EnvCubemap = m_Device->createTexture(desc);
        }

        // Irradiance cubemap
        {
            nvrhi::TextureDesc desc;
            desc.width  = IRRADIANCE_MAP_SIZE;
            desc.height = IRRADIANCE_MAP_SIZE;
            desc.arraySize = 6;
            desc.dimension = nvrhi::TextureDimension::TextureCube;
            desc.format = nvrhi::Format::RGBA16_FLOAT;
            desc.debugName = "IrradianceMap";
            desc.initialState  = nvrhi::ResourceStates::UnorderedAccess;
            desc.keepInitialState = true;
            desc.isUAV = true;
            m_IrradianceMap = m_Device->createTexture(desc);
        }

        // Prefiltered environment cubemap (with mips)
        {
            nvrhi::TextureDesc desc;
            desc.width  = PREFILTER_MAP_SIZE;
            desc.height = PREFILTER_MAP_SIZE;
            desc.arraySize = 6;
            desc.mipLevels = PREFILTER_MIP_LEVELS;
            desc.dimension = nvrhi::TextureDimension::TextureCube;
            desc.format = nvrhi::Format::RGBA16_FLOAT;
            desc.debugName = "PrefilteredMap";
            desc.initialState  = nvrhi::ResourceStates::UnorderedAccess;
            desc.keepInitialState = true;
            desc.isUAV = true;
            m_PrefilteredMap = m_Device->createTexture(desc);
        }

        // BRDF LUT (generate once)
        if (!m_BRDFLutGenerated)
        {
            nvrhi::TextureDesc desc;
            desc.width  = BRDF_LUT_SIZE;
            desc.height = BRDF_LUT_SIZE;
            desc.format = nvrhi::Format::RG16_FLOAT;
            desc.debugName = "BRDFLut";
            desc.initialState  = nvrhi::ResourceStates::UnorderedAccess;
            desc.keepInitialState = true;
            desc.isUAV = true;
            m_BRDFLut = m_Device->createTexture(desc);
        }

        // ─── Dispatch compute shaders ───
        nvrhi::CommandListHandle cmd = m_Device->createCommandList();
        cmd->open();

        struct IBLConstants {
            uint32_t FaceIndex;
            uint32_t Size;
            float    Roughness;
            uint32_t _pad;
        };

        // Step 1: Equirect → Cubemap (6 faces)
        for (uint32_t face = 0; face < 6; face++)
        {
            IBLConstants constants;
            constants.FaceIndex = face;
            constants.Size = ENV_CUBEMAP_SIZE;
            constants.Roughness = 0.0f;
            constants._pad = 0;
            cmd->writeBuffer(m_IBLConstantBuffer, &constants, sizeof(constants));

            nvrhi::BindingSetDesc bsDesc;
            bsDesc.bindings = {
                nvrhi::BindingSetItem::ConstantBuffer(0, m_IBLConstantBuffer),
                nvrhi::BindingSetItem::Texture_SRV(0, equirectHandle),
                nvrhi::BindingSetItem::Sampler(0, m_IBLLinearClampSampler),
                nvrhi::BindingSetItem::Texture_UAV(0, m_EnvCubemap)
            };
            auto bindingSet = m_Device->createBindingSet(bsDesc, m_EquirectToCubeBindingLayout);

            nvrhi::ComputeState state;
            state.pipeline = m_EquirectToCubePipeline;
            state.addBindingSet(bindingSet);
            cmd->setComputeState(state);
            cmd->dispatch((ENV_CUBEMAP_SIZE + 15) / 16, (ENV_CUBEMAP_SIZE + 15) / 16, 1);
        }

        // Step 2: Irradiance Convolution (6 faces)
        for (uint32_t face = 0; face < 6; face++)
        {
            IBLConstants constants;
            constants.FaceIndex = face;
            constants.Size = IRRADIANCE_MAP_SIZE;
            constants.Roughness = 0.0f;
            constants._pad = 0;
            cmd->writeBuffer(m_IBLConstantBuffer, &constants, sizeof(constants));

            nvrhi::BindingSetDesc bsDesc;
            bsDesc.bindings = {
                nvrhi::BindingSetItem::ConstantBuffer(0, m_IBLConstantBuffer),
                nvrhi::BindingSetItem::Texture_SRV(0, m_EnvCubemap),
                nvrhi::BindingSetItem::Sampler(0, m_IBLLinearClampSampler),
                nvrhi::BindingSetItem::Texture_UAV(0, m_IrradianceMap)
            };
            auto bindingSet = m_Device->createBindingSet(bsDesc, m_IrradianceBindingLayout);

            nvrhi::ComputeState state;
            state.pipeline = m_IrradiancePipeline;
            state.addBindingSet(bindingSet);
            cmd->setComputeState(state);
            cmd->dispatch((IRRADIANCE_MAP_SIZE + 7) / 8, (IRRADIANCE_MAP_SIZE + 7) / 8, 1);
        }

        // Step 3: Prefilter Environment (6 faces × N mips)
        for (int mip = 0; mip < PREFILTER_MIP_LEVELS; mip++)
        {
            int mipSize = PREFILTER_MAP_SIZE >> mip;
            float roughness = (float)mip / (float)(PREFILTER_MIP_LEVELS - 1);

            for (uint32_t face = 0; face < 6; face++)
            {
                IBLConstants constants;
                constants.FaceIndex = face;
                constants.Size = mipSize;
                constants.Roughness = roughness;
                constants._pad = 0;
                cmd->writeBuffer(m_IBLConstantBuffer, &constants, sizeof(constants));

                nvrhi::BindingSetDesc bsDesc;
                bsDesc.bindings = {
                    nvrhi::BindingSetItem::ConstantBuffer(0, m_IBLConstantBuffer),
                    nvrhi::BindingSetItem::Texture_SRV(0, m_EnvCubemap),
                    nvrhi::BindingSetItem::Sampler(0, m_IBLLinearClampSampler),
                    nvrhi::BindingSetItem::Texture_UAV(0, m_PrefilteredMap, nvrhi::Format::UNKNOWN, nvrhi::TextureSubresourceSet(mip, 1, 0, 6))
                };
                auto bindingSet = m_Device->createBindingSet(bsDesc, m_PrefilterBindingLayout);

                nvrhi::ComputeState state;
                state.pipeline = m_PrefilterPipeline;
                state.addBindingSet(bindingSet);
                cmd->setComputeState(state);
                cmd->dispatch((mipSize + 7) / 8, (mipSize + 7) / 8, 1);
            }
        }

        // Step 4: BRDF Integration LUT (once)
        if (!m_BRDFLutGenerated)
        {
            IBLConstants constants;
            constants.FaceIndex = 0;
            constants.Size = BRDF_LUT_SIZE;
            constants.Roughness = 0.0f;
            constants._pad = 0;
            cmd->writeBuffer(m_IBLConstantBuffer, &constants, sizeof(constants));

            nvrhi::BindingSetDesc bsDesc;
            bsDesc.bindings = {
                nvrhi::BindingSetItem::ConstantBuffer(0, m_IBLConstantBuffer),
                nvrhi::BindingSetItem::Texture_UAV(0, m_BRDFLut)
            };
            auto bindingSet = m_Device->createBindingSet(bsDesc, m_BRDFBindingLayout);

            nvrhi::ComputeState state;
            state.pipeline = m_BRDFPipeline;
            state.addBindingSet(bindingSet);
            cmd->setComputeState(state);
            cmd->dispatch((BRDF_LUT_SIZE + 15) / 16, (BRDF_LUT_SIZE + 15) / 16, 1);

            m_BRDFLutGenerated = true;
        }

        cmd->close();
        m_Device->executeCommandList(cmd);
        m_Device->waitForIdle();

        m_CurrentHDRIPath = skylightData.HDRIPath;
        VG_CORE_INFO("StandardPipeline: HDRI processing complete for '{}'", m_CurrentHDRIPath);
    }

    void StandardPipeline::CreateResources()
    {
        // Release old resources in proper order: framebuffer first, then textures
        m_Framebuffer = nullptr;
        m_ColorTexture = nullptr;
        m_DepthTexture = nullptr;

        if (m_Width <= 0 || m_Height <= 0) return;

        // --- Color Attachment ---
        nvrhi::TextureDesc colorDesc;
        colorDesc.width  = m_Width;
        colorDesc.height = m_Height;
        colorDesc.format = nvrhi::Format::RGBA8_UNORM;
        colorDesc.isRenderTarget = true;
        colorDesc.debugName = "SceneColor";
        colorDesc.initialState  = nvrhi::ResourceStates::ShaderResource;
        colorDesc.keepInitialState = true;
        colorDesc.clearValue = nvrhi::Color(0.2f, 0.2f, 0.2f, 1.0f);
        m_ColorTexture = m_Device->createTexture(colorDesc);

        if (!m_ColorTexture)
        {
            VG_CORE_ERROR("StandardPipeline: Failed to create color texture!");
            return;
        }

        // --- Depth Attachment ---
        nvrhi::TextureDesc depthDesc;
        depthDesc.width  = m_Width;
        depthDesc.height = m_Height;
        depthDesc.format = nvrhi::Format::D32;
        depthDesc.isRenderTarget = true;
        depthDesc.debugName = "SceneDepth";
        depthDesc.initialState  = nvrhi::ResourceStates::DepthWrite;
        depthDesc.keepInitialState = true;
        depthDesc.clearValue = nvrhi::Color(1.0f);
        m_DepthTexture = m_Device->createTexture(depthDesc);

        if (!m_DepthTexture)
        {
            VG_CORE_ERROR("StandardPipeline: Failed to create depth texture!");
            return;
        }

        // --- Framebuffer (color + depth) ---
        nvrhi::FramebufferDesc framebufferDesc;
        framebufferDesc.addColorAttachment(m_ColorTexture);
        framebufferDesc.setDepthAttachment(m_DepthTexture);
        m_Framebuffer = m_Device->createFramebuffer(framebufferDesc);

        if (!m_Framebuffer)
        {
            VG_CORE_ERROR("StandardPipeline: Failed to create framebuffer!");
        }
        else
        {
            nvrhi::CommandListHandle clearCmdList = m_Device->createCommandList();
            clearCmdList->open();
            nvrhi::utils::ClearColorAttachment(clearCmdList, m_Framebuffer, 0, nvrhi::Color(0.2f, 0.2f, 0.2f, 1.0f));
            nvrhi::utils::ClearDepthStencilAttachment(clearCmdList, m_Framebuffer, 1.0f, 0u);
            clearCmdList->close();
            m_Device->executeCommandList(clearCmdList);
        }

        // Also recreate entity ID resources at the same resolution
        CreateEntityIDResources();
    }

    void StandardPipeline::CreateShadowResources()
    {
        m_ShadowMapFramebuffer = nullptr;
        m_ShadowMapTexture = nullptr;

        // --- Directional Shadow Map Depth Texture (D32, fixed resolution) ---
        nvrhi::TextureDesc shadowDesc;
        shadowDesc.width  = SHADOW_MAP_SIZE;
        shadowDesc.height = SHADOW_MAP_SIZE;
        shadowDesc.format = nvrhi::Format::D32;
        shadowDesc.isRenderTarget = true;
        shadowDesc.debugName = "DirShadowMap";
        shadowDesc.initialState  = nvrhi::ResourceStates::ShaderResource;
        shadowDesc.keepInitialState = true;
        shadowDesc.clearValue = nvrhi::Color(1.0f);
        m_ShadowMapTexture = m_Device->createTexture(shadowDesc);

        if (!m_ShadowMapTexture)
        {
            VG_CORE_ERROR("StandardPipeline: Failed to create directional shadow map texture!");
            return;
        }

        // --- Directional Shadow Framebuffer (depth-only) ---
        nvrhi::FramebufferDesc shadowFBDesc;
        shadowFBDesc.setDepthAttachment(m_ShadowMapTexture);
        m_ShadowMapFramebuffer = m_Device->createFramebuffer(shadowFBDesc);

        if (!m_ShadowMapFramebuffer)
            VG_CORE_ERROR("StandardPipeline: Failed to create directional shadow map framebuffer!");
        else
            VG_CORE_INFO("StandardPipeline: Directional shadow map created ({}x{})", SHADOW_MAP_SIZE, SHADOW_MAP_SIZE);

        // --- Spot Shadow Map Depth Texture (D32, smaller resolution) ---
        m_SpotShadowMapFramebuffer = nullptr;
        m_SpotShadowMapTexture = nullptr;

        nvrhi::TextureDesc spotShadowDesc;
        spotShadowDesc.width  = SPOT_SHADOW_MAP_SIZE;
        spotShadowDesc.height = SPOT_SHADOW_MAP_SIZE;
        spotShadowDesc.format = nvrhi::Format::D32;
        spotShadowDesc.isRenderTarget = true;
        spotShadowDesc.debugName = "SpotShadowMap";
        spotShadowDesc.initialState  = nvrhi::ResourceStates::ShaderResource;
        spotShadowDesc.keepInitialState = true;
        spotShadowDesc.clearValue = nvrhi::Color(1.0f);
        m_SpotShadowMapTexture = m_Device->createTexture(spotShadowDesc);

        if (!m_SpotShadowMapTexture)
        {
            VG_CORE_ERROR("StandardPipeline: Failed to create spot shadow map texture!");
            return;
        }

        // --- Spot Shadow Framebuffer (depth-only) ---
        nvrhi::FramebufferDesc spotShadowFBDesc;
        spotShadowFBDesc.setDepthAttachment(m_SpotShadowMapTexture);
        m_SpotShadowMapFramebuffer = m_Device->createFramebuffer(spotShadowFBDesc);

        if (!m_SpotShadowMapFramebuffer)
            VG_CORE_ERROR("StandardPipeline: Failed to create spot shadow map framebuffer!");
        else
            VG_CORE_INFO("StandardPipeline: Spot shadow map created ({}x{})", SPOT_SHADOW_MAP_SIZE, SPOT_SHADOW_MAP_SIZE);
    }

    void StandardPipeline::CreateEntityIDResources()
    {
        m_EntityIDFramebuffer = nullptr;
        m_EntityIDTexture = nullptr;
        m_EntityIDDepthTexture = nullptr;
        m_EntityIDStagingTexture = nullptr;

        if (m_Width <= 0 || m_Height <= 0) return;

        // --- Entity ID Render Target (R32_SINT) ---
        nvrhi::TextureDesc entityIDDesc;
        entityIDDesc.width  = m_Width;
        entityIDDesc.height = m_Height;
        entityIDDesc.format = nvrhi::Format::R32_SINT;
        entityIDDesc.isRenderTarget = true;
        entityIDDesc.debugName = "EntityIDTexture";
        entityIDDesc.initialState  = nvrhi::ResourceStates::RenderTarget;
        entityIDDesc.keepInitialState = true;
        m_EntityIDTexture = m_Device->createTexture(entityIDDesc);

        // --- Separate Depth for Entity ID pass ---
        nvrhi::TextureDesc entityDepthDesc;
        entityDepthDesc.width  = m_Width;
        entityDepthDesc.height = m_Height;
        entityDepthDesc.format = nvrhi::Format::D32;
        entityDepthDesc.isRenderTarget = true;
        entityDepthDesc.debugName = "EntityIDDepth";
        entityDepthDesc.initialState  = nvrhi::ResourceStates::DepthWrite;
        entityDepthDesc.keepInitialState = true;
        entityDepthDesc.clearValue = nvrhi::Color(1.0f);
        m_EntityIDDepthTexture = m_Device->createTexture(entityDepthDesc);

        // --- Entity ID Framebuffer ---
        nvrhi::FramebufferDesc entityFBDesc;
        entityFBDesc.addColorAttachment(m_EntityIDTexture);
        entityFBDesc.setDepthAttachment(m_EntityIDDepthTexture);
        m_EntityIDFramebuffer = m_Device->createFramebuffer(entityFBDesc);

        // --- 1×1 Staging texture for CPU readback (NVRHI D3D12 requires slice.x==0 on map) ---
        nvrhi::TextureDesc stagingDesc;
        stagingDesc.width  = 1;
        stagingDesc.height = 1;
        stagingDesc.format = nvrhi::Format::R32_SINT;
        stagingDesc.debugName = "EntityID_Staging";
        m_EntityIDStagingTexture = m_Device->createStagingTexture(stagingDesc, nvrhi::CpuAccessMode::Read);

        if (!m_EntityIDFramebuffer)
            VG_CORE_ERROR("StandardPipeline: Failed to create Entity ID framebuffer!");
    }

    void StandardPipeline::Resize(int width, int height)
    {
        if (m_Width == width && m_Height == height) return;

        if(m_Device) {
            m_Device->waitForIdle();
        }

        m_Width = width;
        m_Height = height;

        // Recreate color texture + framebuffer
        CreateResources();

        // Recreate PSO with the new framebuffer (format may be same but NVRHI needs the reference)
        if (m_VertexShader && m_PixelShader && m_InputLayout && m_Framebuffer)
        {
            nvrhi::GraphicsPipelineDesc pipelineDesc;
            pipelineDesc.VS             = m_VertexShader;
            pipelineDesc.PS             = m_PixelShader;
            pipelineDesc.inputLayout    = m_InputLayout;
            pipelineDesc.bindingLayouts = { m_BindingLayout };
            pipelineDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::Back;
            pipelineDesc.renderState.rasterState.frontCounterClockwise  = true;
            pipelineDesc.renderState.depthStencilState.depthTestEnable  = true;
            pipelineDesc.renderState.depthStencilState.depthWriteEnable = true;
            pipelineDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::Less;

            m_Pipeline = m_Device->createGraphicsPipeline(pipelineDesc, m_Framebuffer);
            if (!m_Pipeline)
                VG_CORE_ERROR("StandardPipeline::Resize: Failed to recreate PSO!");
        }

        // Recreate entity ID PSO with new framebuffer
        if (m_EntityIDVertexShader && m_EntityIDPixelShader && m_EntityIDInputLayout && m_EntityIDFramebuffer)
        {
            nvrhi::GraphicsPipelineDesc entityPipelineDesc;
            entityPipelineDesc.VS = m_EntityIDVertexShader;
            entityPipelineDesc.PS = m_EntityIDPixelShader;
            entityPipelineDesc.inputLayout = m_EntityIDInputLayout;
            entityPipelineDesc.bindingLayouts = { m_EntityIDBindingLayout };
            entityPipelineDesc.renderState.rasterState.cullMode              = nvrhi::RasterCullMode::Back;
            entityPipelineDesc.renderState.rasterState.frontCounterClockwise  = true;
            entityPipelineDesc.renderState.depthStencilState.depthTestEnable  = true;
            entityPipelineDesc.renderState.depthStencilState.depthWriteEnable = true;
            entityPipelineDesc.renderState.depthStencilState.depthFunc        = nvrhi::ComparisonFunc::Less;

            m_EntityIDPipeline = m_Device->createGraphicsPipeline(entityPipelineDesc, m_EntityIDFramebuffer);
            if (!m_EntityIDPipeline)
                VG_CORE_ERROR("StandardPipeline::Resize: Failed to recreate Entity ID PSO!");
        }

        // NOTE: Shadow map PSO does NOT need recreation on viewport resize — it uses a fixed-size framebuffer.
    }

    void StandardPipeline::BeginFrame()
    {
        if (!m_CommandList || !m_Framebuffer) return;

        m_CommandList->open();

        // Clear color and depth each frame
        nvrhi::utils::ClearColorAttachment(m_CommandList, m_Framebuffer, 0, nvrhi::Color(0.2f, 0.2f, 0.2f, 1.0f));
        nvrhi::utils::ClearDepthStencilAttachment(m_CommandList, m_Framebuffer, 1.0f, 0u);

        // Clear entity ID buffer to -1 (no entity)
        if (m_EntityIDFramebuffer)
        {
            // Clear the integer render target to -1
            nvrhi::utils::ClearColorAttachment(m_CommandList, m_EntityIDFramebuffer, 0, nvrhi::Color(-1.0f, 0.0f, 0.0f, 0.0f));
            nvrhi::utils::ClearDepthStencilAttachment(m_CommandList, m_EntityIDFramebuffer, 1.0f, 0u);
        }

        // Clear shadow map depths
        if (m_ShadowMapFramebuffer)
        {
            nvrhi::utils::ClearDepthStencilAttachment(m_CommandList, m_ShadowMapFramebuffer, 1.0f, 0u);
        }
        if (m_SpotShadowMapFramebuffer)
        {
            nvrhi::utils::ClearDepthStencilAttachment(m_CommandList, m_SpotShadowMapFramebuffer, 1.0f, 0u);
        }
    }


    void StandardPipeline::EndFrame()
    {
        if (!m_CommandList) return;

        m_CommandList->close();
        
        // Execute the command list immediately
        m_Device->executeCommandList(m_CommandList);
    }

    void StandardPipeline::Render(const std::vector<DrawCommand>& drawQueue)
    {
        // --- Diagnostic gate ---
        if (!m_CommandList)   { VG_CORE_WARN("StandardPipeline::Render: no CommandList!"); return; }
        if (!m_Framebuffer)   { VG_CORE_WARN("StandardPipeline::Render: no Framebuffer!"); return; }
        if (!m_Pipeline)      { VG_CORE_WARN("StandardPipeline::Render: no PSO!"); return; }
        if (drawQueue.empty()){ VG_CORE_WARN("StandardPipeline::Render: draw queue is EMPTY"); return; }

       
        // Use the camera ViewProjection set by the EditorCamera (or fallback to base default)
        glm::mat4 viewProj = m_ViewProjection;

        // ═══════════════════════════════════════════════
        // Find the first shadow-casting directional light
        // and compute camera-following light-space VP matrix
        // ═══════════════════════════════════════════════
        glm::mat4 lightViewProj(1.0f);
        bool hasShadowLight = false;
        float shadowBias = 0.002f;

        for (const auto& light : m_SceneLights)
        {
            float lightType = light.Params.w;
            if (lightType < 0.5f && light.CastShadows)  // Directional + CastShadows
            {
                glm::vec3 lightDir = glm::normalize(glm::vec3(light.Direction));
                float shadowExtent = light.ShadowDistance;
                shadowBias = light.ShadowBias;

                float shadowNear = 0.1f;
                float shadowFar  = shadowExtent * 4.0f; // far plane = 4× extent for good coverage

                // Choose a stable up vector
                glm::vec3 up = (glm::abs(lightDir.y) > 0.99f)
                                   ? glm::vec3(0.0f, 0.0f, 1.0f)
                                   : glm::vec3(0.0f, 1.0f, 0.0f);

                // Center the shadow volume on the camera position
                glm::vec3 shadowCenter = m_CameraPosition;

                // Position the light "camera" behind the shadow center
                glm::vec3 lightPos = shadowCenter - lightDir * (shadowFar * 0.5f);

                glm::mat4 lightView = glm::lookAt(lightPos, lightPos + lightDir, up);
                glm::mat4 lightProj = glm::orthoRH_ZO(-shadowExtent, shadowExtent,
                                                      -shadowExtent, shadowExtent,
                                                      shadowNear, shadowFar);

                // ─── Texel Snapping ───
                // Prevent shadow shimmer when the camera moves by snapping
                // the projection to shadow-map texel boundaries.
                {
                    glm::mat4 shadowMVP = lightProj * lightView;
                    glm::vec4 shadowOrigin = shadowMVP * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
                    shadowOrigin *= (float)SHADOW_MAP_SIZE * 0.5f;

                    glm::vec4 roundedOrigin = glm::round(shadowOrigin);
                    glm::vec4 roundOffset = roundedOrigin - shadowOrigin;
                    roundOffset *= 2.0f / (float)SHADOW_MAP_SIZE;
                    roundOffset.z = 0.0f;
                    roundOffset.w = 0.0f;

                    lightProj[3] += roundOffset;
                }

                lightViewProj = lightProj * lightView;
                hasShadowLight = true;
                break;
            }
        }

        // ═══════════════════════════════════════════════
        // Shadow Map Pass (depth-only, from light's perspective)
        // ═══════════════════════════════════════════════
        if (hasShadowLight && m_ShadowPipeline && m_ShadowMapFramebuffer)
        {
            for (const auto& cmd : drawQueue)
            {
                if (!cmd.Mesh) continue;

                auto vertexBuffer = cmd.Mesh->GetVertexBuffer();
                auto indexBuffer  = cmd.Mesh->GetIndexBuffer();
                if (!vertexBuffer || !indexBuffer) continue;

                const auto& subMeshes = cmd.Mesh->GetSubMeshes();

                for (const auto& subMesh : subMeshes)
                {
                    // Write shadow constant buffer: lightViewProj + worldMatrix
                    struct ShadowConstants {
                        glm::mat4 lightViewProj;
                        glm::mat4 worldMatrix;
                    } shadowConstants;
                    shadowConstants.lightViewProj = lightViewProj;
                    shadowConstants.worldMatrix   = cmd.Transform;
                    m_CommandList->writeBuffer(m_ShadowConstantBuffer, &shadowConstants, sizeof(shadowConstants));

                    // Binding set
                    nvrhi::BindingSetDesc shadowBindingSetDesc;
                    shadowBindingSetDesc.bindings = {
                        nvrhi::BindingSetItem::ConstantBuffer(0, m_ShadowConstantBuffer)
                    };
                    nvrhi::BindingSetHandle shadowBindingSet = m_Device->createBindingSet(shadowBindingSetDesc, m_ShadowBindingLayout);

                    // Graphics state
                    nvrhi::GraphicsState shadowState;
                    shadowState.pipeline    = m_ShadowPipeline;
                    shadowState.framebuffer = m_ShadowMapFramebuffer;
                    shadowState.viewport.addViewportAndScissorRect(nvrhi::Viewport((float)SHADOW_MAP_SIZE, (float)SHADOW_MAP_SIZE));
                    shadowState.addBindingSet(shadowBindingSet);

                    nvrhi::VertexBufferBinding vbb;
                    vbb.buffer = vertexBuffer; vbb.offset = 0; vbb.slot = 0;
                    shadowState.addVertexBuffer(vbb);

                    nvrhi::IndexBufferBinding ibb;
                    ibb.buffer = indexBuffer; ibb.format = nvrhi::Format::R32_UINT; ibb.offset = 0;
                    shadowState.setIndexBuffer(ibb);

                    m_CommandList->setGraphicsState(shadowState);

                    nvrhi::DrawArguments drawArgs;
                    drawArgs.vertexCount         = subMesh.IndexCount;
                    drawArgs.instanceCount       = 1;
                    drawArgs.startIndexLocation  = subMesh.BaseIndex;
                    drawArgs.startVertexLocation = subMesh.BaseVertex;
                    m_CommandList->drawIndexed(drawArgs);
                }
            }
        }

        // ═══════════════════════════════════════════════
        // Find the first shadow-casting spot light
        // and compute perspective light-space VP matrix
        // ═══════════════════════════════════════════════
        glm::mat4 spotLightViewProj(1.0f);
        bool hasSpotShadowLight = false;
        float spotShadowBias = 0.002f;
        int spotShadowLightIndex = -1;

        for (int li = 0; li < (int)m_SceneLights.size(); ++li)
        {
            const auto& light = m_SceneLights[li];
            float lightType = light.Params.w;
            if (lightType > 1.5f && lightType < 2.5f && light.CastShadows)  // Spot + CastShadows
            {
                glm::vec3 spotPos = glm::vec3(light.Position);
                glm::vec3 spotDir = glm::normalize(glm::vec3(light.Direction));
                float outerAngleCos = light.Params.z;
                float outerAngleRad = glm::acos(glm::clamp(outerAngleCos, -1.0f, 1.0f));
                // Add 5% margin to the FOV to avoid hard cutoff at cone edge
                float spotFovRad = glm::min(outerAngleRad * 2.0f * 1.05f, glm::radians(179.0f));
                float spotRadius = light.Params.x;
                spotShadowBias = light.ShadowBias;

                // Near plane: use a ratio of the radius for better depth precision
                float spotNear = glm::max(0.1f, spotRadius * 0.01f);

                // Choose a stable up vector
                glm::vec3 up = (glm::abs(spotDir.y) > 0.99f)
                                   ? glm::vec3(0.0f, 0.0f, 1.0f)
                                   : glm::vec3(0.0f, 1.0f, 0.0f);

                glm::mat4 spotView = glm::lookAt(spotPos, spotPos + spotDir, up);
                glm::mat4 spotProj = glm::perspectiveRH_ZO(
                    spotFovRad,     // vertical FOV in radians (with margin)
                    1.0f,           // aspect ratio = 1 (square shadow map)
                    spotNear,       // near plane (proportional to radius)
                    spotRadius      // far plane = light radius
                );

                spotLightViewProj = spotProj * spotView;
                hasSpotShadowLight = true;
                spotShadowLightIndex = li;
                break;
            }
        }

        // ═══════════════════════════════════════════════
        // Spot Shadow Map Pass (depth-only, from spot light's perspective)
        // ═══════════════════════════════════════════════
        if (hasSpotShadowLight && m_SpotShadowPipeline && m_SpotShadowMapFramebuffer)
        {
            for (const auto& cmd : drawQueue)
            {
                if (!cmd.Mesh) continue;

                auto vertexBuffer = cmd.Mesh->GetVertexBuffer();
                auto indexBuffer  = cmd.Mesh->GetIndexBuffer();
                if (!vertexBuffer || !indexBuffer) continue;

                const auto& subMeshes = cmd.Mesh->GetSubMeshes();

                for (const auto& subMesh : subMeshes)
                {
                    struct ShadowConstants {
                        glm::mat4 lightViewProj;
                        glm::mat4 worldMatrix;
                    } shadowConstants;
                    shadowConstants.lightViewProj = spotLightViewProj;
                    shadowConstants.worldMatrix   = cmd.Transform;
                    m_CommandList->writeBuffer(m_ShadowConstantBuffer, &shadowConstants, sizeof(shadowConstants));

                    nvrhi::BindingSetDesc shadowBindingSetDesc;
                    shadowBindingSetDesc.bindings = {
                        nvrhi::BindingSetItem::ConstantBuffer(0, m_ShadowConstantBuffer)
                    };
                    nvrhi::BindingSetHandle shadowBindingSet = m_Device->createBindingSet(shadowBindingSetDesc, m_ShadowBindingLayout);

                    nvrhi::GraphicsState shadowState;
                    shadowState.pipeline    = m_SpotShadowPipeline;
                    shadowState.framebuffer = m_SpotShadowMapFramebuffer;
                    shadowState.viewport.addViewportAndScissorRect(nvrhi::Viewport((float)SPOT_SHADOW_MAP_SIZE, (float)SPOT_SHADOW_MAP_SIZE));
                    shadowState.addBindingSet(shadowBindingSet);

                    nvrhi::VertexBufferBinding vbb;
                    vbb.buffer = vertexBuffer; vbb.offset = 0; vbb.slot = 0;
                    shadowState.addVertexBuffer(vbb);

                    nvrhi::IndexBufferBinding ibb;
                    ibb.buffer = indexBuffer; ibb.format = nvrhi::Format::R32_UINT; ibb.offset = 0;
                    shadowState.setIndexBuffer(ibb);

                    m_CommandList->setGraphicsState(shadowState);

                    nvrhi::DrawArguments drawArgs;
                    drawArgs.vertexCount         = subMesh.IndexCount;
                    drawArgs.instanceCount       = 1;
                    drawArgs.startIndexLocation  = subMesh.BaseIndex;
                    drawArgs.startVertexLocation = subMesh.BaseVertex;
                    m_CommandList->drawIndexed(drawArgs);
                }
            }
        }

        // ═══════════════════════════════════════════════
        // Upload Scene Lights into b1 (once per frame)
        // ═══════════════════════════════════════════════
        {
            // GPU light layout: 4 × vec4 per light (64 bytes each — no LightViewProj/CastShadows)
            struct GPULightData {
                glm::vec4 ColorIntensity;
                glm::vec4 Position;
                glm::vec4 Direction;
                glm::vec4 Params;
            };
            struct LightCBuffer {
                GPULightData Lights[MAX_LIGHTS];
                int       ActiveLightCount;
                int       _pad0, _pad1, _pad2;
            } lightCB{};

            int count = static_cast<int>(m_SceneLights.size());
            if (count > MAX_LIGHTS) count = MAX_LIGHTS;
            for (int i = 0; i < count; ++i)
            {
                lightCB.Lights[i].ColorIntensity = m_SceneLights[i].ColorIntensity;
                lightCB.Lights[i].Position       = m_SceneLights[i].Position;
                lightCB.Lights[i].Direction      = m_SceneLights[i].Direction;
                lightCB.Lights[i].Params         = m_SceneLights[i].Params;
            }
            lightCB.ActiveLightCount = count;

            m_CommandList->writeBuffer(m_LightConstantBuffer, &lightCB, sizeof(lightCB));
        }

        // ═══════════════════════════════════════════════
        // IBL / Skylight: lazy HDRI processing + upload skylight CB (b2)
        // ═══════════════════════════════════════════════
        if (m_SkylightData.IsValid && !m_SkylightData.HDRIPath.empty())
        {
            // Lazy-process the HDRI if path changed (compute pipeline runs outside the open cmdlist)
            if (m_SkylightData.HDRIPath != m_CurrentHDRIPath && m_AssetManager)
            {
                // Close current command list, process HDRI, then reopen
                m_CommandList->close();
                m_Device->executeCommandList(m_CommandList);
                ProcessHDRI(m_AssetManager);
                m_CommandList->open();
            }
        }

        // Determine IBL textures to bind (real or fallback)
        bool hasSkylight = m_SkylightData.IsValid && !m_CurrentHDRIPath.empty() && m_IrradianceMap && m_PrefilteredMap && m_BRDFLut;
        nvrhi::TextureHandle irradianceHandle  = hasSkylight ? m_IrradianceMap  : m_DefaultBlackCubemap;
        nvrhi::TextureHandle prefilteredHandle  = hasSkylight ? m_PrefilteredMap : m_DefaultBlackCubemap;
        nvrhi::TextureHandle brdfLutHandle      = hasSkylight ? m_BRDFLut        : m_DefaultBRDFLut;

        // Upload skylight constant buffer (b2)
        {
            struct SkylightCB {
                float intensity;
                float hasSkylight;
                float maxReflectionLod;
                float _pad;
                glm::vec3 tint;
                float _pad2;
            } skylightCB;
            skylightCB.intensity = hasSkylight ? m_SkylightData.Intensity : 0.0f;
            skylightCB.hasSkylight = hasSkylight ? 1.0f : 0.0f;
            skylightCB.maxReflectionLod = (float)(PREFILTER_MIP_LEVELS - 1);
            skylightCB._pad = 0.0f;
            skylightCB.tint = hasSkylight ? m_SkylightData.Tint : glm::vec3(1.0f);
            skylightCB._pad2 = 0.0f;
            m_CommandList->writeBuffer(m_IBLConstantBuffer, &skylightCB, sizeof(skylightCB));
        }

        // ═══════════════════════════════════════════════
        // Skybox Draw Pass (renders HDRI env cube behind all geometry)
        // ═══════════════════════════════════════════════
        if (hasSkylight && m_SkyboxPipeline && m_SkyboxVertexBuffer && m_EnvCubemap)
        {
            // Build a rotation-only ViewProjection for the skybox.
            // Strip camera translation from the view matrix by zeroing columns [3] (world-space offset).
            // glm matrices are column-major: mat[col][row]
            // In a lookAt view matrix, the translation is encoded in column 3.
            glm::mat4 viewRotOnly = m_ViewMatrix;
            viewRotOnly[3][0] = 0.0f;
            viewRotOnly[3][1] = 0.0f;
            viewRotOnly[3][2] = 0.0f;
            viewRotOnly[3][3] = 1.0f;

            glm::mat4 skyVP = m_ProjectionMatrix * viewRotOnly;

            m_CommandList->writeBuffer(m_SkyboxConstantBuffer, &skyVP, sizeof(glm::mat4));

            struct SkyboxParams { float intensity; float exposure; float _p0, _p1; } skyParams;
            skyParams.intensity = m_SkylightData.Intensity;
            skyParams.exposure  = 0.0f;  // 0 = no additional exposure boost
            skyParams._p0 = 0.f; skyParams._p1 = 0.f;
            m_CommandList->writeBuffer(m_SkyboxParamsBuffer, &skyParams, sizeof(skyParams));

            nvrhi::BindingSetDesc skyBSDesc;
            skyBSDesc.bindings = {
                nvrhi::BindingSetItem::ConstantBuffer(0, m_SkyboxConstantBuffer),
                nvrhi::BindingSetItem::ConstantBuffer(1, m_SkyboxParamsBuffer),
                nvrhi::BindingSetItem::Texture_SRV(0, m_EnvCubemap),
                nvrhi::BindingSetItem::Sampler(0, m_IBLLinearClampSampler)
            };
            auto skyBindingSet = m_Device->createBindingSet(skyBSDesc, m_SkyboxBindingLayout);

            nvrhi::GraphicsState skyState;
            skyState.pipeline    = m_SkyboxPipeline;
            skyState.framebuffer = m_Framebuffer;
            skyState.viewport.addViewportAndScissorRect(nvrhi::Viewport((float)m_Width, (float)m_Height));
            skyState.addBindingSet(skyBindingSet);

            nvrhi::VertexBufferBinding vbb;
            vbb.buffer = m_SkyboxVertexBuffer;
            vbb.offset = 0;
            vbb.slot   = 0;
            skyState.addVertexBuffer(vbb);

            m_CommandList->setGraphicsState(skyState);

            nvrhi::DrawArguments skyDraw;
            skyDraw.vertexCount   = 36;
            skyDraw.instanceCount = 1;
            m_CommandList->draw(skyDraw);
        }

        for (const auto& cmd : drawQueue)
        {
            if (!cmd.Mesh) { VG_CORE_WARN("StandardPipeline::Render: null mesh"); continue; }

            auto vertexBuffer = cmd.Mesh->GetVertexBuffer();
            auto indexBuffer  = cmd.Mesh->GetIndexBuffer();

            if (!vertexBuffer || !indexBuffer) { VG_CORE_WARN("StandardPipeline::Render: null buffers"); continue; }

            const auto& subMeshes = cmd.Mesh->GetSubMeshes();
            const auto& meshMaterials = cmd.Mesh->GetMaterials();

            // Draw each submesh with its own texture binding
            for (const auto& subMesh : subMeshes)
            {
                // --- Resolve the material for this submesh (per-slot fallback) ---
                // Priority: MaterialOverride[slot] → mesh-embedded material[slot] → default
                std::shared_ptr<Material> resolvedMat = nullptr;

                // Try override first
                if (subMesh.MaterialIndex < cmd.Materials.size() && cmd.Materials[subMesh.MaterialIndex])
                {
                    resolvedMat = cmd.Materials[subMesh.MaterialIndex];
                }
                // Fall back to mesh-embedded material
                else if (subMesh.MaterialIndex < meshMaterials.size() && meshMaterials[subMesh.MaterialIndex])
                {
                    resolvedMat = meshMaterials[subMesh.MaterialIndex];
                }

                // --- Resolve texture and color from the material ---
                nvrhi::TextureHandle albedoHandle = m_DefaultWhiteTexture;
                glm::vec4 matColor(1.0f, 1.0f, 1.0f, 0.0f); // default white, w=0 means no texture

                if (resolvedMat)
                {
                    auto diffuseTex = resolvedMat->GetTexture("DiffuseTexture");
                    if (diffuseTex && diffuseTex->GetHandle())
                    {
                        albedoHandle = diffuseTex->GetHandle();
                        matColor.w = 1.0f; // has texture
                    }
                    else
                    {
                        glm::vec3 albedo = resolvedMat->GetVector3("AlbedoColor", glm::vec3(0.8f));
                        matColor = glm::vec4(albedo, 0.0f);
                    }
                }

                // --- Write per-submesh constants (includes directional + spot shadow data) ---
                struct Constants {
                    glm::mat4 projectionView;
                    glm::mat4 worldMatrix;
                    glm::vec4 materialColor;     // xyz = color, w = hasTexture
                    glm::mat4 lightViewProj;     // directional light shadow VP
                    glm::vec4 shadowParams;      // x = bias, y = hasShadow, z/w = reserved
                    glm::mat4 spotLightViewProj; // spot light shadow VP
                    glm::vec4 spotShadowParams;  // x = bias, y = hasSpotShadow, z = spotLightIndex, w = reserved
                } constants;
                constants.projectionView    = viewProj;
                constants.worldMatrix       = cmd.Transform;
                constants.materialColor     = matColor;
                constants.lightViewProj     = lightViewProj;
                constants.shadowParams      = glm::vec4(shadowBias, hasShadowLight ? 1.0f : 0.0f, 0.0f, 0.0f);
                constants.spotLightViewProj = spotLightViewProj;
                constants.spotShadowParams  = glm::vec4(spotShadowBias, hasSpotShadowLight ? 1.0f : 0.0f, (float)spotShadowLightIndex, 0.0f);
                m_CommandList->writeBuffer(m_ConstantBuffer, &constants, sizeof(constants));

                // --- Build binding set with CB + lights CB + skylight CB + textures + samplers ---
                nvrhi::BindingSetDesc bindingSetDesc;
                bindingSetDesc.bindings = {
                    nvrhi::BindingSetItem::ConstantBuffer(0, m_ConstantBuffer),
                    nvrhi::BindingSetItem::ConstantBuffer(1, m_LightConstantBuffer),
                    nvrhi::BindingSetItem::ConstantBuffer(2, m_IBLConstantBuffer),
                    nvrhi::BindingSetItem::Texture_SRV(0, albedoHandle),
                    nvrhi::BindingSetItem::Texture_SRV(1, m_ShadowMapTexture),
                    nvrhi::BindingSetItem::Texture_SRV(2, m_SpotShadowMapTexture),
                    nvrhi::BindingSetItem::Texture_SRV(3, irradianceHandle),
                    nvrhi::BindingSetItem::Texture_SRV(4, prefilteredHandle),
                    nvrhi::BindingSetItem::Texture_SRV(5, brdfLutHandle),
                    nvrhi::BindingSetItem::Sampler(0, m_LinearSampler),
                    nvrhi::BindingSetItem::Sampler(1, m_ShadowComparisonSampler),
                    nvrhi::BindingSetItem::Sampler(2, m_IBLLinearClampSampler)
                };
                nvrhi::BindingSetHandle bindingSet = m_Device->createBindingSet(bindingSetDesc, m_BindingLayout);

                // --- Full graphics state ---
                nvrhi::GraphicsState state;
                state.pipeline    = m_Pipeline;
                state.framebuffer = m_Framebuffer;
                state.viewport.addViewportAndScissorRect(nvrhi::Viewport((float)m_Width, (float)m_Height));
                state.addBindingSet(bindingSet);

                nvrhi::VertexBufferBinding vbb;
                vbb.buffer = vertexBuffer; vbb.offset = 0; vbb.slot = 0;
                state.addVertexBuffer(vbb);

                nvrhi::IndexBufferBinding ibb;
                ibb.buffer = indexBuffer; ibb.format = nvrhi::Format::R32_UINT; ibb.offset = 0;
                state.setIndexBuffer(ibb);

                m_CommandList->setGraphicsState(state);

                nvrhi::DrawArguments drawArgs;
                drawArgs.vertexCount         = subMesh.IndexCount;
                drawArgs.instanceCount       = 1;
                drawArgs.startIndexLocation  = subMesh.BaseIndex;
                drawArgs.startVertexLocation = subMesh.BaseVertex;
                m_CommandList->drawIndexed(drawArgs);
            }
        }

        // ═══════════════════════════════════════════════
        // Entity ID Picking Pass (second pass, same geometry)
        // ═══════════════════════════════════════════════
        if (m_EntityIDPipeline && m_EntityIDFramebuffer)
        {
            for (const auto& cmd : drawQueue)
            {
                if (!cmd.Mesh || cmd.EntityID < 0) continue;

                auto vertexBuffer = cmd.Mesh->GetVertexBuffer();
                auto indexBuffer  = cmd.Mesh->GetIndexBuffer();
                if (!vertexBuffer || !indexBuffer) continue;

                const auto& subMeshes = cmd.Mesh->GetSubMeshes();

                for (const auto& subMesh : subMeshes)
                {
                    // Write entity ID constant buffer
                    struct EntityIDConstants {
                        glm::mat4 projectionView;
                        glm::mat4 worldMatrix;
                        int       entityID;
                        int       _pad0;
                        int       _pad1;
                        int       _pad2;
                    } entityConstants;
                    entityConstants.projectionView = viewProj;
                    entityConstants.worldMatrix    = cmd.Transform;
                    entityConstants.entityID       = cmd.EntityID;
                    entityConstants._pad0 = 0;
                    entityConstants._pad1 = 0;
                    entityConstants._pad2 = 0;
                    m_CommandList->writeBuffer(m_EntityIDConstantBuffer, &entityConstants, sizeof(entityConstants));

                    // Binding set
                    nvrhi::BindingSetDesc entityBindingSetDesc;
                    entityBindingSetDesc.bindings = {
                        nvrhi::BindingSetItem::ConstantBuffer(0, m_EntityIDConstantBuffer)
                    };
                    nvrhi::BindingSetHandle entityBindingSet = m_Device->createBindingSet(entityBindingSetDesc, m_EntityIDBindingLayout);

                    // Graphics state
                    nvrhi::GraphicsState entityState;
                    entityState.pipeline    = m_EntityIDPipeline;
                    entityState.framebuffer = m_EntityIDFramebuffer;
                    entityState.viewport.addViewportAndScissorRect(nvrhi::Viewport((float)m_Width, (float)m_Height));
                    entityState.addBindingSet(entityBindingSet);

                    nvrhi::VertexBufferBinding vbb;
                    vbb.buffer = vertexBuffer; vbb.offset = 0; vbb.slot = 0;
                    entityState.addVertexBuffer(vbb);

                    nvrhi::IndexBufferBinding ibb;
                    ibb.buffer = indexBuffer; ibb.format = nvrhi::Format::R32_UINT; ibb.offset = 0;
                    entityState.setIndexBuffer(ibb);

                    m_CommandList->setGraphicsState(entityState);

                    nvrhi::DrawArguments drawArgs;
                    drawArgs.vertexCount         = subMesh.IndexCount;
                    drawArgs.instanceCount       = 1;
                    drawArgs.startIndexLocation  = subMesh.BaseIndex;
                    drawArgs.startVertexLocation = subMesh.BaseVertex;
                    m_CommandList->drawIndexed(drawArgs);
                }
            }
        }
    }

    int StandardPipeline::ReadPixelEntityID(int x, int y)
    {
        if (!m_EntityIDTexture || !m_EntityIDStagingTexture || !m_Device)
            return -1;

        if (x < 0 || x >= m_Width || y < 0 || y >= m_Height)
            return -1;

        // Copy single pixel from GPU entity ID texture at (x,y) to 1×1 staging at (0,0)
        nvrhi::CommandListHandle readbackCmd = m_Device->createCommandList();
        readbackCmd->open();

        // Source: the pixel we clicked
        nvrhi::TextureSlice srcSlice;
        srcSlice.x = x;
        srcSlice.y = y;
        srcSlice.width = 1;
        srcSlice.height = 1;
        srcSlice.setMipLevel(0);

        // Destination: always (0,0) in the 1×1 staging texture
        nvrhi::TextureSlice dstSlice;
        dstSlice.x = 0;
        dstSlice.y = 0;
        dstSlice.width = 1;
        dstSlice.height = 1;
        dstSlice.setMipLevel(0);

        readbackCmd->copyTexture(m_EntityIDStagingTexture, dstSlice, m_EntityIDTexture, srcSlice);
        readbackCmd->close();
        m_Device->executeCommandList(readbackCmd);
        m_Device->waitForIdle();

        // Map the 1×1 staging texture at (0,0)
        int entityID = -1;
        size_t rowPitch = 0;
        void* mappedData = m_Device->mapStagingTexture(m_EntityIDStagingTexture, dstSlice, nvrhi::CpuAccessMode::Read, &rowPitch);
        if (mappedData)
        {
            entityID = *static_cast<int*>(mappedData);
            m_Device->unmapStagingTexture(m_EntityIDStagingTexture);
        }

        return entityID;
    }

}
