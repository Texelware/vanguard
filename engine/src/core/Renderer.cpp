#include "Vanguard/Core/Renderer.h"
#include "Vanguard/Core/StandardPipeline.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{
    Renderer::Renderer() = default;

    Renderer::~Renderer() = default;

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

        // Default to StandardPipeline
        if (!m_Pipeline)
        {
            m_Pipeline = std::make_unique<StandardPipeline>();
        }

        m_Pipeline->Initialize(m_Device, m_Width, m_Height);
    }

    void Renderer::LoadShaders(class AssetManagerSubsystem* assetManager)
    {
        if (m_Pipeline)
        {
            m_Pipeline->LoadShaders(assetManager);
        }
    }

    void Renderer::Resize(int width, int height)
    {
        m_Width = width;
        m_Height = height;

        if (m_Pipeline)
        {
            m_Pipeline->Resize(m_Width, m_Height);
        }
    }

    void Renderer::BeginFrame()
    {
        if (m_Pipeline)
        {
            m_Pipeline->BeginFrame();
        }
    }

    void Renderer::EndFrame()
    {
        if (m_Pipeline)
        {
            m_Pipeline->EndFrame();
        }
    }

    void Renderer::Render(const std::vector<DrawCommand>& drawQueue)
    {
        if (m_Pipeline)
        {
            m_Pipeline->Render(drawQueue);
        }
    }

    void Renderer::SetViewProjection(const glm::mat4& viewProjection)
    {
        if (m_Pipeline)
        {
            m_Pipeline->SetViewProjection(viewProjection);
        }
    }

    void Renderer::SetViewMatrix(const glm::mat4& view)
    {
        if (m_Pipeline)
            m_Pipeline->SetViewMatrix(view);
    }

    void Renderer::SetProjectionMatrix(const glm::mat4& proj)
    {
        if (m_Pipeline)
            m_Pipeline->SetProjectionMatrix(proj);
    }

    void Renderer::SetSceneLights(const std::vector<LightData>& lights)
    {
        if (m_Pipeline)
        {
            m_Pipeline->SetSceneLights(lights);
        }
    }

    void Renderer::SetCameraPosition(const glm::vec3& cameraPos)
    {
        if (m_Pipeline)
        {
            m_Pipeline->SetCameraPosition(cameraPos);
        }
    }

    void Renderer::SetSkylightData(const SkylightData& data)
    {
        if (m_Pipeline)
        {
            m_Pipeline->SetSkylightData(data);
        }
    }

    nvrhi::TextureHandle Renderer::GetOutputTexture() const
    {
        if (m_Pipeline)
        {
            return m_Pipeline->GetOutputTexture();
        }
        return nullptr;
    }

    void Renderer::SetPipeline(std::unique_ptr<RenderPipeline> pipeline)
    {
        if (m_Device)
        {
            m_Device->waitForIdle();
        }

        m_Pipeline = std::move(pipeline);

        if (m_Pipeline && m_Device)
        {
            m_Pipeline->Initialize(m_Device, m_Width, m_Height);
        }
    }

    int Renderer::ReadPixelEntityID(int x, int y)
    {
        if (m_Pipeline)
        {
            return m_Pipeline->ReadPixelEntityID(x, y);
        }
        return -1;
    }
}
