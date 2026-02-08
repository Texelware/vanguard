#pragma once

#include "Vanguard/Core/Module.h"

namespace Vanguard::core
{
    /**
     * @brief The UI Module
     * Loads the UI System (currently ImGui based)
     */
    class UIModule : public Module
    {
    public:
        void StartupModule() override;
        void ShutdownModule() override;
        const char* GetModuleName() const override { return "UI"; }
        
        std::vector<std::string> GetDependencies() const override
        {
            return { "Core" };
        }
    };

} // namespace Vanguard::core
