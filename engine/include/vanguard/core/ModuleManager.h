#pragma once

#include "Vanguard/Core/Module.h"
#include "Vanguard/Core/Base.h"
#include <vector>
#include <unordered_map>
#include <string>
#include <memory>

namespace Vanguard::core
{
    // Forward declaration
    class SubsystemManager;

    /**
     * @brief Manages all engine modules (like Unreal's FModuleManager)
     * 
     * Responsible for:
     * - Loading/unloading modules
     * - Managing module lifecycle
     * - Resolving module dependencies
     * - Providing access to loaded modules
     */
    class ModuleManager
    {
    public:
        ModuleManager() = default;
        ~ModuleManager() = default;

        /**
         * @brief Register a module (static/built-in)
         * @param module Module instance (ownership transferred)
         * @return Pointer to the registered module
         */
        template<typename T>
        T* RegisterModule()
        {
            static_assert(std::is_base_of<Module, T>::value, "T must inherit from Module");
            
            auto module = new T();
            RegisterModuleInternal(module);
            return module;
        }

        /**
         * @brief Register a module instance
         * @param module Module pointer (ownership transferred)
         */
        void RegisterModuleInternal(Module* module);

        /**
         * @brief Load all registered modules
         * Modules are loaded in dependency order
         * @param subsystemManager Subsystem manager for modules to register subsystems
         */
        void LoadAllModules(SubsystemManager* subsystemManager);

        /**
         * @brief Unload all modules
         * Modules are unloaded in reverse dependency order
         */
        void UnloadAllModules();

        /**
         * @brief Get a module by type
         * @tparam T Module type
         * @return Pointer to module or nullptr if not found
         */
        template<typename T>
        T* GetModule()
        {
            for (auto& pair : m_Modules)
            {
                T* casted = dynamic_cast<T*>(pair.second.get());
                if (casted)
                    return casted;
            }
            return nullptr;
        }

        /**
         * @brief Get a module by name
         * @param moduleName Name of the module
         * @return Pointer to module or nullptr if not found
         */
        Module* GetModule(const std::string& moduleName);

        /**
         * @brief Check if a module is loaded
         * @param moduleName Name of the module
         */
        bool IsModuleLoaded(const std::string& moduleName) const;

        /**
         * @brief Get number of loaded modules
         */
        size_t GetModuleCount() const { return m_Modules.size(); }

        /**
         * @brief Static registration for built-in modules (called by VANGUARD_REGISTER_MODULE macro)
         */
        static void StaticRegisterModule(Module* module);

    private:
        std::unordered_map<std::string, std::unique_ptr<Module>> m_Modules;
        std::vector<std::string> m_LoadOrder;  // Topologically sorted
        SubsystemManager* m_SubsystemManager = nullptr;

        /**
         * @brief Resolve module dependencies and determine load order
         */
        void ResolveModuleDependencies();

        /**
         * @brief Sort modules by dependencies using topological sort
         */
        void SortModulesByDependencies();

        /**
         * @brief Static storage for modules registered before ModuleManager exists
         */
        static std::vector<Module*>& GetPendingModules();
    };

} // namespace Vanguard::core
