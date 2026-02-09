#include "Vanguard/Vanguard.h"
#include "Vanguard/Editor/EditorModule.h"
#include "Vanguard/Core/Modules/UIModule.h"
#include "Vanguard/Core/Modules/ProjectModule.h"

// EditorModule is auto-registered via VANGUARD_REGISTER_MODULE in EditorModule.cpp
// UIModule and ProjectModule are NOT auto-registered - they're editor-specific

/**
 * @brief EditorEngine - Configures the engine for Editor usage
 * Explicitly loads UIModule and ProjectModule which are required for editor.
 * Game applications won't load these modules - they use packaged assets directly.
 */
class EditorEngine : public Vanguard::core::Engine
{
protected:
    void RegisterModules() override
    {
        // Register core modules (Window, Input)
        Vanguard::core::Engine::RegisterModules();
        
        // Editor requires Project module for creating/opening projects
        // ProjectModule is NOT auto-registered to avoid loading it in shipped game builds
        m_ModuleManager.RegisterModule<Vanguard::core::ProjectModule>();
        
        // Editor requires UI module for ImGui panels
        m_ModuleManager.RegisterModule<Vanguard::core::UIModule>();

        // Register the main Editor logic module
        m_ModuleManager.RegisterModule<Vanguard::editor::EditorModule>();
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
