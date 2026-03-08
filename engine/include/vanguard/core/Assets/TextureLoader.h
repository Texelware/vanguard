#pragma once

#include "Vanguard/Core/AssetLoader.h"
#include "Vanguard/Core/Assets/Texture.h"
#include <nvrhi/nvrhi.h>

namespace Vanguard::core
{
    class TextureLoader : public AssetLoader
    {
    public:
        TextureLoader(nvrhi::IDevice* device);
        virtual ~TextureLoader() = default;

        virtual bool CanLoad(const std::string& extension) const override;
        virtual Ref<Asset> Load(const std::string& path) override;

    private:
        Ref<Asset> LoadHDR(const std::string& path);

        nvrhi::IDevice* m_Device;
        nvrhi::CommandListHandle m_CommandList;
    };
}
