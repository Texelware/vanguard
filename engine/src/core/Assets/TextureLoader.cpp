#include "Vanguard/Core/Assets/TextureLoader.h"
#include "Vanguard/Core/Log.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace Vanguard::core
{
    TextureLoader::TextureLoader(nvrhi::IDevice* device)
        : m_Device(device)
    {
        // Create a dedicated command list for texture uploading if needed, 
        // or just use immediate if device supports it. 
        // For simplicity, we create one.
        m_CommandList = m_Device->createCommandList();
    }

    bool TextureLoader::CanLoad(const std::string& extension) const
    {
        return extension == ".png" || extension == ".jpg" || extension == ".tga" || extension == ".bmp";
    }

    Ref<Asset> TextureLoader::Load(const std::string& path)
    {
        int width, height, channels;
        stbi_set_flip_vertically_on_load(1); // Optional: OpenGL usually wants this, DX12 doesn't always. 
        // For 3D models, usually flip logic depends on UVs. Let's keep it default (0) or check consistency.
        // NVRHI/DX12 usually has Top-Left origin (0,0). STB reads Top-Left. So no flip needed?
        // Wait, standard UVs (OpenGL style) have (0,0) at Bottom-Left.
        // Let's assume standard behavior:
        stbi_set_flip_vertically_on_load(0); 

        stbi_uc* data = stbi_load(path.c_str(), &width, &height, &channels, 4); // Force RGBA

        if (!data)
        {
            VG_CORE_ERROR("Failed to load texture: {}", path);
            return nullptr;
        }

        nvrhi::TextureDesc desc;
        desc.width = width;
        desc.height = height;
        desc.format = nvrhi::Format::RGBA8_UNORM;
        desc.debugName = path;
        desc.initialState = nvrhi::ResourceStates::ShaderResource;
        desc.keepInitialState = true;

        nvrhi::TextureHandle handle = m_Device->createTexture(desc);

        if (handle)
        {
            m_CommandList->open();
            m_CommandList->writeTexture(handle, 0, 0, data, width * 4);
            m_CommandList->close();
            m_Device->executeCommandList(m_CommandList);
        }
        
        stbi_image_free(data);

        return std::make_shared<Texture>(handle);
    }
}
