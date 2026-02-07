#include "Vanguard/Vanguard.h"
#include "Vanguard/Editor/EditorModule.h"
#include "Vanguard/Core/Modules/UIModule.h"

// Editor module is auto-registered via VANGUARD_REGISTER_MODULE in EditorModule.cpp

/**
 * @brief EditorEngine - Configures the engine for Editor usage
 * Ensures UIModule is loaded.
 */
class EditorEngine : public Vanguard::core::Engine
{
protected:
    void RegisterModules() override
    {
        // Register core modules (Window, Input)
        Vanguard::core::Engine::RegisterModules();
        
        // Editor requires UI, so we explicitly register it
        // This prevents the linker from stripping it and ensures it's available
        m_ModuleManager.RegisterModule<Vanguard::core::UIModule>();
    }
};

int main()
{
    // Create editor engine
    EditorEngine engine;
    
    // Initialize (loads all registered modules)
    engine.Initialize();

    // Run the main loop
    engine.Run();

    // Shutdown
    engine.Shutdown();

    return 0;
}
