#include "Vanguard/Core/Assets/Shader.h"

namespace Vanguard::core
{
    Shader::Shader(nvrhi::ShaderHandle handle, const std::vector<uint8_t>& bytecode)
        : m_Handle(handle), m_Bytecode(bytecode)
    {
        m_Type = EAssetType::Shader;
    }
}
