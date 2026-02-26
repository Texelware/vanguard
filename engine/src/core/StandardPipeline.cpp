#include "Vanguard/Core/StandardPipeline.h"
#include <nvrhi/utils.h>
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/Subsystems/AssetManagerSubsystem.h"
#include "Vanguard/Core/Assets/Shader.h"
#include "Vanguard/Core/Assets/Material.h"
#include "Vanguard/Core/Assets/Texture.h"
#include "Vanguard/Core/Engine.h"
#include "Vanguard/Platform/FileSystem.h"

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
