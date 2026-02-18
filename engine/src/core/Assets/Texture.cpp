#include "Vanguard/Core/Assets/Texture.h"

namespace Vanguard::core
{
    Texture::Texture(nvrhi::TextureHandle handle)
        : m_Handle(handle)
    {
        m_Type = EAssetType::Texture;
    }

    uint32_t Texture::GetWidth() const 
    { 
        return m_Handle ? m_Handle->getDesc().width : 0; 
    }

    uint32_t Texture::GetHeight() const 
    { 
        return m_Handle ? m_Handle->getDesc().height : 0; 
    }
}
