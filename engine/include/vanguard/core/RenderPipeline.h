#pragma once
#include <nvrhi/nvrhi.h>
#include <glm/glm.hpp>
#include <vector>
#include "Vanguard/Core/Rendering/DrawCommand.h"

namespace Vanguard::core {
    class RenderPipeline {
    public:
        virtual ~RenderPipeline() = default;

        virtual void Initialize(nvrhi::IDevice* device, int width, int height) = 0;
        virtual void LoadShaders(class AssetManagerSubsystem* assetManager) = 0;
        virtual void Resize(int width, int height) = 0;
        virtual void BeginFrame() = 0;
        virtual void EndFrame() = 0;
        virtual nvrhi::TextureHandle GetOutputTexture() const = 0;
        virtual void Render(const std::vector<DrawCommand>& drawQueue) = 0;

        /**
         * @brief Read the entity ID at the given pixel coordinate from the picking buffer.
         *        Returns -1 if no entity was hit or if picking is not supported.
         * @param x  Pixel X coordinate in the render target
         * @param y  Pixel Y coordinate in the render target
         */
        virtual int ReadPixelEntityID(int x, int y) { return -1; }

        /**
         * @brief Set the camera's combined View*Projection matrix for this frame.
         *        Called before Render(). If never called, pipelines should use a
         *        sensible default (identity or a static camera).
         */
        void SetViewProjection(const glm::mat4& viewProjection) { m_ViewProjection = viewProjection; }
        const glm::mat4& GetViewProjection() const { return m_ViewProjection; }

    protected:
        glm::mat4 m_ViewProjection { 1.0f };
    };
}
