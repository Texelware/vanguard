#pragma once
#include <nvrhi/nvrhi.h>

namespace Vanguard::core {
    class RenderPipeline {
    public:
        virtual ~RenderPipeline() = default;

        virtual void Initialize(nvrhi::IDevice* device, int width, int height) = 0;
        virtual void Resize(int width, int height) = 0;
        virtual void BeginFrame() = 0;
        virtual void EndFrame() = 0;
        virtual nvrhi::TextureHandle GetOutputTexture() const = 0;
    };
}
