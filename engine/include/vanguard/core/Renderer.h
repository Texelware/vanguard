#pragma once

#include <nvrhi/nvrhi.h>
#include <memory>
#include <glm/glm.hpp>
#include "Vanguard/Core/RenderPipeline.h"

namespace Vanguard::core
{
    class Renderer
    {
    public:
        Renderer();
        ~Renderer();

        // Initialize with NVRHI device
        void Initialize(nvrhi::IDevice* device, int width, int height);
        
        // Load shaders - call AFTER AssetManagerSubsystem is ready
        void LoadShaders(class AssetManagerSubsystem* assetManager);
        
        // Resize render targets
        void Resize(int width, int height);

        // Core rendering flow
        void BeginFrame();
        void EndFrame();
        
        void Render(const std::vector<DrawCommand>& drawQueue);

        // Set camera ViewProjection for the current frame (forwarded to active pipeline)
        void SetViewProjection(const glm::mat4& viewProjection);

        // Set view and projection separately (needed for skybox)
        void SetViewMatrix(const glm::mat4& view);
        void SetProjectionMatrix(const glm::mat4& proj);

        // Set scene lights for the current frame (forwarded to active pipeline)
        void SetSceneLights(const std::vector<LightData>& lights);

        // Set camera world position for shadow frustum centering
        void SetCameraPosition(const glm::vec3& cameraPos);

        // Set skylight (HDRI environment) data for this frame
        void SetSkylightData(const SkylightData& data);
    
        // Get the final rendered texture
        nvrhi::TextureHandle GetOutputTexture() const;

        // Read entity ID at pixel for viewport picking
        int ReadPixelEntityID(int x, int y);

        // Set the active pipeline
        void SetPipeline(std::unique_ptr<RenderPipeline> pipeline);

    private:
        nvrhi::IDevice* m_Device = nullptr;
        
        std::unique_ptr<RenderPipeline> m_Pipeline;

        int m_Width = 0;
        int m_Height = 0;

    };
}
