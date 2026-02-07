#pragma once

#include <string>
#include <vector>
#include <typeindex>

namespace Vanguard::core
{
    // Forward declaration
    class ModuleManager;
    class SubsystemManager;

    /**
     * @brief Base interface for engine modules (like Unreal's IModuleInterface)
     * 
     * Modules are high-level organizational units that can contain:
     * - Subsystems
     * - Resources
     * - Game code
     * - Editor tools
     * 
     * Examples:
     * - CoreModule (engine core)
     * - RendererModule (rendering system)
     * - PhysicsModule (physics engine)
     * - EditorModule (editor-only features)
     * - GameModule (your game code)
     */
    class Module
    {
        friend class ModuleManager;

    public:
        virtual ~Module() = default;

        /**
         * @brief Called when module is loaded
         * Use this to register subsystems, initialize resources, etc.
         */
        virtual void StartupModule() = 0;

        /**
         * @brief Called when module is unloaded
         * Use this to cleanup resources, unregister subsystems, etc.
         */
        virtual void ShutdownModule() = 0;

        /**
         * @brief Get the name of this module
         * Must be unique across all modules
         */
        virtual const char* GetModuleName() const = 0;

        /**
         * @brief Get the list of module dependencies
         * These modules will be loaded before this one
         * @return Vector of module names this module depends on
         */
        virtual std::vector<std::string> GetDependencies() const { return {}; }

        /**
         * @brief Check if this module supports hot-reloading
         * Default: false (most modules don't support it)
         */
        virtual bool SupportsHotReload() const { return false; }

        /**
         * @brief Check if this module is currently loaded
         */
        bool IsLoaded() const { return m_IsLoaded; }

    protected:
        /**
         * @brief Get subsystem manager (available during StartupModule)
         * Use this to register subsystems
         */
        SubsystemManager* GetSubsystemManager() { return m_SubsystemManager; }

        /**
         * @brief Require a dependency (convenience for declaring dependencies)
         */
        static std::string DependsOn(const char* moduleName)
        {
            return std::string(moduleName);
        }

    private:
        bool m_IsLoaded = false;
        SubsystemManager* m_SubsystemManager = nullptr;

        /**
         * @brief Internal: Set subsystem manager (called by ModuleManager)
         */
        void SetSubsystemManager(SubsystemManager* manager)
        {
            m_SubsystemManager = manager;
        }

        /**
         * @brief Internal: Set loaded state (called by ModuleManager)
         */
        void SetLoaded(bool loaded)
        {
            m_IsLoaded = loaded;
        }
    };

} // namespace Vanguard::core

/**
 * @brief Module registration macro (like Unreal's IMPLEMENT_MODULE)
 * 
 * Usage in your module's .cpp file:
 * 
 * class MyModule : public Module {
 *     void StartupModule() override { }
 *     void ShutdownModule() override { }
 *     const char* GetModuleName() const override { return "MyModule"; }
 * };
 * 
 * VANGUARD_IMPLEMENT_MODULE(MyModule)
 */
#define VANGUARD_IMPLEMENT_MODULE(ModuleClass) \
    extern "C" { \
        __declspec(dllexport) Vanguard::core::Module* CreateModule() { \
            return new ModuleClass(); \
        } \
        __declspec(dllexport) void DestroyModule(Vanguard::core::Module* module) { \
            delete module; \
        } \
    }

/**
 * @brief Static module registration (for built-in modules)
 * Automatically registers module on program startup
 */
#define VANGUARD_REGISTER_MODULE(ModuleClass) \
    namespace { \
        struct ModuleClass##_AutoRegister { \
            ModuleClass##_AutoRegister() { \
                Vanguard::core::ModuleManager::StaticRegisterModule(new ModuleClass()); \
            } \
        }; \
        static ModuleClass##_AutoRegister g_##ModuleClass##_AutoRegister; \
    }
