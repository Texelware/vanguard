#pragma once

#include "Vanguard/Core/Asset.h"
#include <nvrhi/nvrhi.h>
#include <vector>

namespace Vanguard::core
{
    class Shader : public Asset
    {
    public:
        Shader(nvrhi::ShaderHandle handle, const std::vector<uint8_t>& bytecode);
        virtual ~Shader() = default;

        nvrhi::ShaderHandle GetHandle() const { return m_Handle; }
        const std::vector<uint8_t>& GetBytecode() const { return m_Bytecode; }

    private:
        nvrhi::ShaderHandle m_Handle;
        std::vector<uint8_t> m_Bytecode;
    };
}
