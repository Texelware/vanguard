#pragma once

#include "Vanguard/Core/Scene.h"
#include "Vanguard/Core/Base.h"

#include <string>

namespace Vanguard::core
{
    class SceneSerializer
    {
    public:
        SceneSerializer(const Ref<Scene>& scene);

        void Serialize(const std::string& filepath);
        bool Deserialize(const std::string& filepath);

    private:
        Ref<Scene> m_Scene;
    };
}
