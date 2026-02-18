#pragma once

#include "Vanguard/Core/AssetLoader.h"
#include "Vanguard/Core/Assets/Shader.h"
#include <nvrhi/nvrhi.h>

// Forward declarations for DXC interfaces to avoid including Windows headers here if possible
struct IDxcUtils;
struct IDxcCompiler3;
struct IDxcIncludeHandler;

namespace Vanguard::core
{
    class ShaderLoader : public AssetLoader
    {
    public:
        ShaderLoader(nvrhi::IDevice* device);
        virtual ~ShaderLoader();

        virtual bool CanLoad(const std::string& extension) const override;
        virtual Ref<Asset> Load(const std::string& path) override;

    private:
        nvrhi::ShaderType GetShaderTypeFromExtension(const std::string& extension) const;
        std::wstring GetShaderProfile(nvrhi::ShaderType type) const;

    private:
        nvrhi::IDevice* m_Device;
        
        // DXC Compiler Interfaces
        IDxcUtils* m_DxcUtils = nullptr;
        IDxcCompiler3* m_DxcCompiler = nullptr;
        IDxcIncludeHandler* m_DxcIncludeHandler = nullptr;
    };
}
