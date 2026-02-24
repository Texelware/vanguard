#include "Vanguard/Core/StandardPipeline.h"
#include <nvrhi/utils.h>
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Assets/Shader.h"
#include "Vanguard/Core/Assets/Material.h"
#include "Vanguard/Core/Assets/Texture.h"
#include "Vanguard/Core/Engine.h"
#include "Vanguard/Platform/FileSystem.h"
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
        nvrhi::BufferDesc constantBufferDesc;
        constantBufferDesc.isConstantBuffer = true;
        constantBufferDesc.byteSize = sizeof(glm::mat4) * 2 + sizeof(glm::vec4); // projView + worldMatrix + materialColor
        constantBufferDesc.isVolatile = true;
        constantBufferDesc.debugName = "StandardPipeline_Constants";
        m_ConstantBuffer = m_Device->createBuffer(constantBufferDesc);

        // Create Binding Layout (device-only, no shaders needed)
        nvrhi::BindingLayoutDesc bindingLayoutDesc;
        bindingLayoutDesc.visibility = nvrhi::ShaderType::All;
        bindingLayoutDesc.bindings = {
            nvrhi::BindingLayoutItem::VolatileConstantBuffer(0), // b0
            nvrhi::BindingLayoutItem::Texture_SRV(0),            // t0 — albedo texture
            nvrhi::BindingLayoutItem::Sampler(0)                 // s0 — linear sampler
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
    }

    void StandardPipeline::BeginFrame()
    {
        if (!m_CommandList || !m_Framebuffer) return;

        m_CommandList->open();

        // Clear color and depth each frame
        nvrhi::utils::ClearColorAttachment(m_CommandList, m_Framebuffer, 0, nvrhi::Color(0.2f, 0.2f, 0.2f, 1.0f));
        nvrhi::utils::ClearDepthStencilAttachment(m_CommandList, m_Framebuffer, 1.0f, 0u);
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

       
        // DX12 clip space uses depth [0,1] — must use RH_ZO variant.
        // GLM default glm::perspective produces [-1,1] (OpenGL) which clips everything on DX12.
        glm::mat4 projection = glm::perspectiveRH_ZO(
            glm::radians(60.0f),
            (float)m_Width / (float)m_Height,
            0.1f, 1000.0f);

        // Camera at (0, 5, 25) looking at origin, Y-up
        glm::mat4 view = glm::lookAt(
            glm::vec3(0.0f, 5.0f, 25.0f),
            glm::vec3(0.0f, 0.0f,  0.0f),
            glm::vec3(0.0f, 1.0f,  0.0f));

        glm::mat4 viewProj = projection * view;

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

                // --- Write per-submesh constants ---
                struct Constants {
                    glm::mat4 projectionView;
                    glm::mat4 worldMatrix;
                    glm::vec4 materialColor; // xyz = color, w = hasTexture
                } constants;
                constants.projectionView = viewProj;
                constants.worldMatrix    = cmd.Transform;
                constants.materialColor  = matColor;
                m_CommandList->writeBuffer(m_ConstantBuffer, &constants, sizeof(constants));

                // --- Build binding set with CB + texture + sampler ---
                nvrhi::BindingSetDesc bindingSetDesc;
                bindingSetDesc.bindings = {
                    nvrhi::BindingSetItem::ConstantBuffer(0, m_ConstantBuffer),
                    nvrhi::BindingSetItem::Texture_SRV(0, albedoHandle),
                    nvrhi::BindingSetItem::Sampler(0, m_LinearSampler)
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
    }

}
