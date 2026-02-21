#include "Vanguard/Core/Assets/Material.h"

namespace Vanguard::core
{
    Material::Material(const std::string& name)
        : m_Name(name)
    {
        m_Type = EAssetType::Material;
    }

    void Material::SetShader(std::shared_ptr<Shader> shader)
    {
        m_Shader = shader;
    }

    // --- Setters ---
    void Material::SetFloat(const std::string& name, float value)
    {
        m_Floats[name] = value;
    }

    void Material::SetInt(const std::string& name, int value)
    {
        m_Ints[name] = value;
    }

    void Material::SetVector3(const std::string& name, const glm::vec3& value)
    {
        m_Vector3s[name] = value;
    }

    void Material::SetVector4(const std::string& name, const glm::vec4& value)
    {
        m_Vector4s[name] = value;
    }

    void Material::SetTexture(const std::string& name, std::shared_ptr<Texture> texture)
    {
        m_Textures[name] = texture;
    }

    // --- Getters ---
    float Material::GetFloat(const std::string& name, float defaultValue) const
    {
        auto it = m_Floats.find(name);
        return (it != m_Floats.end()) ? it->second : defaultValue;
    }

    int Material::GetInt(const std::string& name, int defaultValue) const
    {
        auto it = m_Ints.find(name);
        return (it != m_Ints.end()) ? it->second : defaultValue;
    }

    glm::vec3 Material::GetVector3(const std::string& name, const glm::vec3& defaultValue) const
    {
        auto it = m_Vector3s.find(name);
        return (it != m_Vector3s.end()) ? it->second : defaultValue;
    }

    glm::vec4 Material::GetVector4(const std::string& name, const glm::vec4& defaultValue) const
    {
        auto it = m_Vector4s.find(name);
        return (it != m_Vector4s.end()) ? it->second : defaultValue;
    }

    std::shared_ptr<Texture> Material::GetTexture(const std::string& name) const
    {
        auto it = m_Textures.find(name);
        return (it != m_Textures.end()) ? it->second : nullptr;
    }

    // --- Existence Checks ---
    bool Material::HasFloat(const std::string& name) const { return m_Floats.find(name) != m_Floats.end(); }
    bool Material::HasInt(const std::string& name) const { return m_Ints.find(name) != m_Ints.end(); }
    bool Material::HasVector3(const std::string& name) const { return m_Vector3s.find(name) != m_Vector3s.end(); }
    bool Material::HasVector4(const std::string& name) const { return m_Vector4s.find(name) != m_Vector4s.end(); }
    bool Material::HasTexture(const std::string& name) const { return m_Textures.find(name) != m_Textures.end(); }
}
