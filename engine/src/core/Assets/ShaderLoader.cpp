#include "Vanguard/Core/Assets/ShaderLoader.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Platform/FileSystem.h"

// Windows/DXC includes
#include <windows.h>
#include <dxcapi.h>
#include <wrl/client.h>
#include <vector>
#include <fstream>
#include <sstream>

using Microsoft::WRL::ComPtr;

namespace Vanguard::core
{
    // Helper for wide string conversion
    std::wstring ToWString(const std::string& str)
    {
        if (str.empty()) return std::wstring();
        int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
        std::wstring wstr(size_needed, 0);
        MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstr[0], size_needed);
        return wstr;
    }

    ShaderLoader::ShaderLoader(nvrhi::IDevice* device)
        : m_Device(device)
    {
        // Initialize DXC
        HRESULT hr = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&m_DxcUtils));
        if (FAILED(hr))
        {
            VG_CORE_ERROR("Failed to create DXC Utils instance!");
        }

        hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&m_DxcCompiler));
        if (FAILED(hr))
        {
            VG_CORE_ERROR("Failed to create DXC Compiler instance!");
        }

        if (m_DxcUtils)
        {
            m_DxcUtils->CreateDefaultIncludeHandler(&m_DxcIncludeHandler);
        }
    }

    ShaderLoader::~ShaderLoader()
    {
        if (m_DxcIncludeHandler) m_DxcIncludeHandler->Release();
        if (m_DxcCompiler) m_DxcCompiler->Release();
        if (m_DxcUtils) m_DxcUtils->Release();
    }

    bool ShaderLoader::CanLoad(const std::string& extension) const
    {
        // Check for supported shader extensions
        static const std::vector<std::string> extensions = { 
            ".vs", ".ps", ".cs", ".gs", ".hs", ".ds", ".hlsl" 
        };
        
        for (const auto& ext : extensions)
        {
            if (extension == ext) return true;
        }
        return false;
    }

    nvrhi::ShaderType ShaderLoader::GetShaderTypeFromExtension(const std::string& extension) const
    {
        if (extension == ".vs") return nvrhi::ShaderType::Vertex;
        if (extension == ".ps") return nvrhi::ShaderType::Pixel;
        if (extension == ".cs") return nvrhi::ShaderType::Compute;
        if (extension == ".gs") return nvrhi::ShaderType::Geometry;
        if (extension == ".hs") return nvrhi::ShaderType::Hull;
        if (extension == ".ds") return nvrhi::ShaderType::Domain;
        
        // Only if exact extension matches
        // For .hlsl, caller might need to guess or rely on filename convention
        return nvrhi::ShaderType::None; // Or default?
    }
    
    std::wstring ShaderLoader::GetShaderProfile(nvrhi::ShaderType type) const
    {
        switch (type)
        {
            case nvrhi::ShaderType::Vertex:   return L"vs_6_0";
            case nvrhi::ShaderType::Pixel:    return L"ps_6_0";
            case nvrhi::ShaderType::Compute:  return L"cs_6_0";
            case nvrhi::ShaderType::Geometry: return L"gs_6_0";
            case nvrhi::ShaderType::Hull:     return L"hs_6_0";
            case nvrhi::ShaderType::Domain:   return L"ds_6_0";
            default:                          return L"lib_6_3"; // Library/RayTracing
        }
    }

    Ref<Asset> ShaderLoader::Load(const std::string& path)
    {
        if (!m_DxcCompiler || !m_DxcUtils)
        {
            VG_CORE_ERROR("DXC Compiler not initialized correctly!");
            return nullptr;
        }

        std::filesystem::path fsPath(path);
        if (!std::filesystem::exists(fsPath))
        {
            VG_CORE_ERROR("Shader file not found: {}", path);
            return nullptr;
        }

        // Determine shader type
        std::string ext = fsPath.extension().string();
        nvrhi::ShaderType shaderType = GetShaderTypeFromExtension(ext);
        
        // Handles .hlsl generic extension by checking filename suffix as fallback
        if (shaderType == nvrhi::ShaderType::None)
        {
            std::string filename = fsPath.stem().string();
            if (filename.find("_vs") != std::string::npos) shaderType = nvrhi::ShaderType::Vertex;
            else if (filename.find("_ps") != std::string::npos) shaderType = nvrhi::ShaderType::Pixel;
            else if (filename.find("_cs") != std::string::npos) shaderType = nvrhi::ShaderType::Compute;
            else
            {
                VG_CORE_ERROR("Could not determine shader type from extension or filename for: {}", path);
                return nullptr;
            }
        }

        // Load source code
        // Use IDxcUtils to load file
        ComPtr<IDxcBlobEncoding> pSource;
        std::wstring wPath = ToWString(path);
        HRESULT hr = m_DxcUtils->LoadFile(wPath.c_str(), nullptr, &pSource);
        
        if (FAILED(hr))
        {
            VG_CORE_ERROR("Failed to load shader source file: {}", path);
            return nullptr;
        }

        DxcBuffer Source;
        Source.Ptr = pSource->GetBufferPointer();
        Source.Size = pSource->GetBufferSize();
        Source.Encoding = DXC_CP_ACP;

        std::vector<const wchar_t*> arguments;
        
        // Entry point
        arguments.push_back(L"-E");
        arguments.push_back(L"main"); // Assume main

        // Target Profile
        std::wstring profile = GetShaderProfile(shaderType);
        arguments.push_back(L"-T");
        arguments.push_back(profile.c_str());

        // Debug info (optional)
#ifdef _DEBUG
        arguments.push_back(L"-Zi");
        arguments.push_back(L"-Qembed_debug");
#endif
        // Optimization
        arguments.push_back(L"-O3");

        // Include handler
        // Add include path relative to file
        // (Handled by DefaultIncludeHandler usually, but might need -I)

        // Compile
        ComPtr<IDxcResult> pResults;
        hr = m_DxcCompiler->Compile(
            &Source,
            arguments.data(),
            (uint32_t)arguments.size(),
            m_DxcIncludeHandler,
            IID_PPV_ARGS(&pResults)
        );

        if (FAILED(hr))
        {
            VG_CORE_ERROR("DXC Compile failed call for: {}", path);
            return nullptr;
        }

        // Check errors
        ComPtr<IDxcBlobUtf8> pErrors = nullptr;
        pResults->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&pErrors), nullptr);
        
        if (pErrors && pErrors->GetStringLength() > 0)
        {
            VG_CORE_ERROR("Shader Compilation Error ({}):\n{}", path, (char*)pErrors->GetStringPointer());
            return nullptr;
        }

        // Get Compiled Object
        ComPtr<IDxcBlob> pShaderBlob = nullptr;
        hr = pResults->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&pShaderBlob), nullptr);
        
        if (FAILED(hr) || !pShaderBlob)
        {
            VG_CORE_ERROR("Failed to get compiled object blob for: {}", path);
            return nullptr;
        }

        // Create NVRHI Shader
        std::vector<uint8_t> bytecode(pShaderBlob->GetBufferSize());
        memcpy(bytecode.data(), pShaderBlob->GetBufferPointer(), pShaderBlob->GetBufferSize());

        nvrhi::ShaderDesc desc;
        desc.shaderType = shaderType;
        desc.debugName = fsPath.stem().string();
        desc.entryName = "main";
        desc.shaderType = shaderType; // Typo fix: shaderType field

        nvrhi::ShaderHandle shaderHandle = m_Device->createShader(desc, bytecode.data(), bytecode.size());

        if (!shaderHandle)
        {
            VG_CORE_ERROR("Failed to create NVRHI Shader handle for: {}", path);
            return nullptr;
        }

        return std::make_shared<Shader>(shaderHandle, bytecode);
    }
}
