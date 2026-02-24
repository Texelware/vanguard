#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Scene.h"
#include "Vanguard/Core/Delegate.h"

namespace Vanguard::core
{
    VANGUARD_DECLARE_MULTICAST_DELEGATE_OneParam(FOnActiveSceneChanged, Ref<Scene>);

    class WorldSubsystem : public Subsystem
    {
    public:
        WorldSubsystem();
        virtual ~WorldSubsystem();

        virtual void Initialize() override;
        virtual void Shutdown() override;
        virtual void Tick(float DeltaTime) override;

        virtual const char* GetSubsystemName() const override { return "WorldSubsystem"; }
        virtual std::vector<std::type_index> GetDependencies() const override;

        void CreateNewScene();
        void LoadScene(const std::string& path);
        void SaveScene(const std::string& path);
        Ref<Scene> GetActiveScene() const { return m_ActiveScene; }
        void SetActiveScene(Ref<Scene> scene);

        FOnActiveSceneChanged OnActiveSceneChanged;

    private:
        Ref<Scene> m_ActiveScene;
        
    };
}
