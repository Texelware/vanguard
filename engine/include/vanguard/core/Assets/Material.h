#pragma once

#include "Vanguard/Core/Asset.h"
#include "Vanguard/Core/Assets/Texture.h"
#include "Vanguard/Core/Assets/Shader.h"
#include <glm/glm.hpp>
#include <memory>
#include <unordered_map>
#include <string>

namespace Vanguard::core
{
    class Material : public Asset
    {
    public:
        Material(const std::string& name = "Untitled Material");
        virtual ~Material() = default;

        // --- Shader Management ---
        void SetShader(std::shared_ptr<Shader> shader);
        std::shared_ptr<Shader> GetShader() const { return m_Shader; }

        // --- Generic Parameter Setters ---
        void SetFloat(const std::string& name, float value);
        void SetInt(const std::string& name, int value);
        void SetVector3(const std::string& name, const glm::vec3& value);
        void SetVector4(const std::string& name, const glm::vec4& value);
        void SetTexture(const std::string& name, std::shared_ptr<Texture> texture);

        // --- Generic Parameter Getters ---
        float GetFloat(const std::string& name, float defaultValue = 0.0f) const;
        int GetInt(const std::string& name, int defaultValue = 0) const;
        glm::vec3 GetVector3(const std::string& name, const glm::vec3& defaultValue = glm::vec3(0.0f)) const;
        glm::vec4 GetVector4(const std::string& name, const glm::vec4& defaultValue = glm::vec4(0.0f)) const;
        std::shared_ptr<Texture> GetTexture(const std::string& name) const;

        // --- Check if Parameter Exists ---
        bool HasFloat(const std::string& name) const;
        bool HasInt(const std::string& name) const;
        bool HasVector3(const std::string& name) const;
        bool HasVector4(const std::string& name) const;
        bool HasTexture(const std::string& name) const;

        // --- Access to Underlying Storage (for Editor/Serialization) ---
        const std::unordered_map<std::string, float>& GetFloatParams() const { return m_Floats; }
        const std::unordered_map<std::string, int>& GetIntParams() const { return m_Ints; }
        const std::unordered_map<std::string, glm::vec3>& GetVector3Params() const { return m_Vector3s; }
        const std::unordered_map<std::string, glm::vec4>& GetVector4Params() const { return m_Vector4s; }
        const std::unordered_map<std::string, std::shared_ptr<Texture>>& GetTextureParams() const { return m_Textures; }

        // --- Flags & States ---
        void SetTwoSided(bool twoSided) { m_TwoSided = twoSided; }
        bool IsTwoSided() const { return m_TwoSided; }
        
        void SetTransparent(bool transparent) { m_Transparent = transparent; }
        bool IsTransparent() const { return m_Transparent; }

    private:
        std::string m_Name;
        std::shared_ptr<Shader> m_Shader;

        // Storage
        std::unordered_map<std::string, float> m_Floats;
        std::unordered_map<std::string, int> m_Ints;
        std::unordered_map<std::string, glm::vec3> m_Vector3s;
        std::unordered_map<std::string, glm::vec4> m_Vector4s;
        std::unordered_map<std::string, std::shared_ptr<Texture>> m_Textures;

        // State Flags
        bool m_TwoSided = false;
        bool m_Transparent = false;
    };
}
