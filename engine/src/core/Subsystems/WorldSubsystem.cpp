#include "Vanguard/Core/Subsystems/WorldSubsystem.h"
#include "Vanguard/Core/SceneSerializer.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{
    WorldSubsystem::WorldSubsystem()
    {
    }

    WorldSubsystem::~WorldSubsystem()
    {
        Shutdown();
    }

    void WorldSubsystem::Initialize()
    {
        VG_CORE_INFO("Initializing World Subsystem...");
        CreateNewScene();
    }

    void WorldSubsystem::Shutdown()
    {
        VG_CORE_INFO("Shutting down World Subsystem...");
        m_ActiveScene.reset();
    }

    void WorldSubsystem::Tick(float DeltaTime)
    {
        if (m_ActiveScene)
        {
            m_ActiveScene->OnUpdate(DeltaTime);
        }
    }

    void WorldSubsystem::CreateNewScene()
    {
        m_ActiveScene = CreateRef<Scene>();
        VG_CORE_INFO("Created new active scene");
    }

    void WorldSubsystem::LoadScene(const std::string& path)
    {
        auto newScene = CreateRef<Scene>();
        SceneSerializer serializer(newScene);
        if (serializer.Deserialize(path))
        {
            m_ActiveScene = newScene;
            VG_CORE_INFO("Loaded scene from {0}", path);
        }
    }

    void WorldSubsystem::SaveScene(const std::string& path)
    {
        if (m_ActiveScene)
        {
            SceneSerializer serializer(m_ActiveScene);
            serializer.Serialize(path);
            VG_CORE_INFO("Saved scene to {0}", path);
        }
    }
}
