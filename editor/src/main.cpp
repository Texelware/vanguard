#include "Vanguard/Vanguard.h"
#include "Vanguard/Editor/EditorModule.h"
#include "Vanguard/Core/Modules/UIModule.h"

// EditorModule is auto-registered via VANGUARD_REGISTER_MODULE in EditorModule.cpp
// UIModule is NOT auto-registered - it's editor-specific and games don't need it

/**
 * @brief EditorEngine - Configures the engine for Editor usage
 * Explicitly loads UIModule which is required for editor panels (ImGui).
 * Game applications won't load this module - they only use core 2D rendering.
 */
class EditorEngine : public Vanguard::core::Engine
{
protected:
    void RegisterModules() override
    {
        // Register core modules (Window, Input)
        Vanguard::core::Engine::RegisterModules();
        
        // Editor requires UI module for ImGui panels
        // UIModule is NOT auto-registered to avoid loading it in game builds
        m_ModuleManager.RegisterModule<Vanguard::core::UIModule>();
    }
};

int main()
{
    // Create editor engine
    EditorEngine engine;
    
    // Initialize engine and load all registered modules in dependency order
    engine.Initialize();

    // Run the main loop
    engine.Run();

    // Shutdown
    engine.Shutdown();

    return 0;
}
