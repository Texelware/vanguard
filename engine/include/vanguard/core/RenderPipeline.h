#pragma once
#include <nvrhi/nvrhi.h>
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
    };
}
