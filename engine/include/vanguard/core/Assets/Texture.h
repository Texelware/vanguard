#pragma once

#include "Vanguard/Core/Asset.h"
#include <nvrhi/nvrhi.h>

namespace Vanguard::core
{
    class Texture : public Asset
    {
    public:
        Texture(nvrhi::TextureHandle handle);
        virtual ~Texture() = default;

        nvrhi::TextureHandle GetHandle() const { return m_Handle; }
        
        uint32_t GetWidth() const;
        uint32_t GetHeight() const;

    private:
        nvrhi::TextureHandle m_Handle;
    };
}
