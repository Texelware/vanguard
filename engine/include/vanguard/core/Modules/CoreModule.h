#pragma once

#include "Vanguard/Core/Module.h"

namespace Vanguard::core
{
    /**
     * @brief Core engine module
     * 
     * Contains fundamental engine subsystems needed in both editor and shipped games:
     * - WindowSubsystem
     * - InputSubsystem
     * - AssetRegistrySubsystem
     */
    class CoreModule : public Module
    {
    public:
        void StartupModule() override;
        void ShutdownModule() override;
        const char* GetModuleName() const override { return "Core"; }
    };

} // namespace Vanguard::core
