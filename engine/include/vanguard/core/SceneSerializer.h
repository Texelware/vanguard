#pragma once

#include "Vanguard/Core/Scene.h"
#include "Vanguard/Core/Base.h"

#include <string>

namespace Vanguard::core
{
    class SubsystemManager;

    class SceneSerializer
    {
    public:
        SceneSerializer(const Ref<Scene>& scene, SubsystemManager* subsystemManager = nullptr);

        void Serialize(const std::string& filepath);
        bool Deserialize(const std::string& filepath);

    private:
        Ref<Scene> m_Scene;
        SubsystemManager* m_SubsystemManager;
    };
}
