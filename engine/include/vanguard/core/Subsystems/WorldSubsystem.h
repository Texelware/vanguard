#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Scene.h"

namespace Vanguard::core
{
    class WorldSubsystem : public Subsystem
    {
    public:
        WorldSubsystem();
        virtual ~WorldSubsystem();

        virtual void Initialize() override;
        virtual void Shutdown() override;
        virtual void Tick(float DeltaTime) override;

        virtual const char* GetSubsystemName() const override { return "WorldSubsystem"; }

        void CreateNewScene();
        void LoadScene(const std::string& path);
        void SaveScene(const std::string& path);
        Ref<Scene> GetActiveScene() const { return m_ActiveScene; }

    private:
        Ref<Scene> m_ActiveScene;
        
    };
}
