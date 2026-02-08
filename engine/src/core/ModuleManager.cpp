#include "Vanguard/Core/ModuleManager.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Log.h"
#include <algorithm>
#include <unordered_set>

namespace Vanguard::core
{

    std::vector<Module*>& ModuleManager::GetPendingModules()
    {
        static std::vector<Module*> s_PendingModules;
        return s_PendingModules;
    }

    void ModuleManager::StaticRegisterModule(Module* module)
    {
        // Note: Cannot log here as this runs before Log::Init()
        GetPendingModules().push_back(module);
    }

    void ModuleManager::RegisterModuleInternal(Module* module)
    {
        std::string name = module->GetModuleName();
        
        if (m_Modules.find(name) != m_Modules.end())
        {
            VG_CORE_WARN("Module '{}' already registered!", name);
            delete module;
            return;
        }

        VG_CORE_INFO("Registering module: {}", name);
        m_Modules[name] = std::unique_ptr<Module>(module);
    }

    void ModuleManager::LoadAllModules(SubsystemManager* subsystemManager)
    {
        m_SubsystemManager = subsystemManager;

        // Register any pending static modules first
        auto& pending = GetPendingModules();
        for (auto* module : pending)
        {
            RegisterModuleInternal(module);
        }
        pending.clear();

        if (m_Modules.empty())
        {
            VG_CORE_WARN("No modules to load!");
            return;
        }

        VG_CORE_INFO("Loading {} modules...", m_Modules.size());

        // Resolve dependencies and sort modules
        ResolveModuleDependencies();
        SortModulesByDependencies();

        // Load modules in dependency order
        for (const auto& moduleName : m_LoadOrder)
        {
            auto it = m_Modules.find(moduleName);
            if (it != m_Modules.end())
            {
                auto& module = it->second;
                
                VG_CORE_INFO("Loading module: {}", moduleName);
                
                // Inject subsystem manager for module's use during initialization
                module->SetSubsystemManager(subsystemManager);
                
                // Invoke module's lifecycle initialization hook
                module->StartupModule();
                module->SetLoaded(true);
                
                VG_CORE_INFO("Module '{}' loaded successfully", moduleName);
            }
        }

        VG_CORE_INFO("All modules loaded successfully!");
    }

    void ModuleManager::UnloadAllModules()
    {
        VG_CORE_INFO("Unloading {} modules...", m_Modules.size());

        // Unload in reverse order
        for (auto it = m_LoadOrder.rbegin(); it != m_LoadOrder.rend(); ++it)
        {
            const auto& moduleName = *it;
            auto moduleIt = m_Modules.find(moduleName);
            
            if (moduleIt != m_Modules.end())
            {
                auto& module = moduleIt->second;
                
                if (module->IsLoaded())
                {
                    VG_CORE_INFO("Unloading module: {}", moduleName);
                    module->ShutdownModule();
                    module->SetLoaded(false);
                }
            }
        }

        VG_CORE_INFO("All modules unloaded successfully!");
    }

    Module* ModuleManager::GetModule(const std::string& moduleName)
    {
        auto it = m_Modules.find(moduleName);
        if (it != m_Modules.end())
        {
            return it->second.get();
        }
        return nullptr;
    }

    bool ModuleManager::IsModuleLoaded(const std::string& moduleName) const
    {
        auto it = m_Modules.find(moduleName);
        if (it != m_Modules.end())
        {
            return it->second->IsLoaded();
        }
        return false;
    }

    void ModuleManager::ResolveModuleDependencies()
    {
        VG_CORE_INFO("Resolving module dependencies...");

        for (auto& pair : m_Modules)
        {
            auto& module = pair.second;
            auto dependencies = module->GetDependencies();
            
            if (!dependencies.empty())
            {
                VG_CORE_INFO("  {} requires {} dependencies", 
                    module->GetModuleName(), dependencies.size());
            }

            // Verify all dependencies exist
            for (const auto& depName : dependencies)
            {
                if (m_Modules.find(depName) == m_Modules.end())
                {
                    VG_CORE_ERROR("Module '{}' depends on unregistered module '{}'!", 
                        module->GetModuleName(), depName);
                }
            }
        }
    }

    void ModuleManager::SortModulesByDependencies()
    {
        VG_CORE_INFO("Sorting modules by dependencies...");

        // Build adjacency list for topological sort
        std::unordered_map<std::string, std::vector<std::string>> adjacencyList;
        std::unordered_map<std::string, int> inDegree;

        // Initialize in-degree counters for Kahn's topological sort algorithm
        for (auto& pair : m_Modules)
        {
            inDegree[pair.first] = 0;
        }

        // Build dependency graph
        for (auto& pair : m_Modules)
        {
            const auto& moduleName = pair.first;
            auto& module = pair.second;
            auto dependencies = module->GetDependencies();
            
            for (const auto& depName : dependencies)
            {
                // Dependency -> Module edge
                adjacencyList[depName].push_back(moduleName);
                inDegree[moduleName]++;
            }
        }

        // Topological sort using Kahn's algorithm
        m_LoadOrder.clear();
        std::vector<std::string> queue;

        // Find all modules with no dependencies
        for (auto& pair : inDegree)
        {
            if (pair.second == 0)
            {
                queue.push_back(pair.first);
            }
        }

        while (!queue.empty())
        {
            std::string current = queue.back();
            queue.pop_back();
            m_LoadOrder.push_back(current);

            // Reduce in-degree for dependents
            for (const auto& dependent : adjacencyList[current])
            {
                inDegree[dependent]--;
                if (inDegree[dependent] == 0)
                {
                    queue.push_back(dependent);
                }
            }
        }

        // Check for circular dependencies
        if (m_LoadOrder.size() != m_Modules.size())
        {
            VG_CORE_ERROR("Circular dependency detected in modules!");
        }

        VG_CORE_INFO("Module load order:");
        for (size_t i = 0; i < m_LoadOrder.size(); ++i)
        {
            VG_CORE_INFO("  {}. {}", i + 1, m_LoadOrder[i]);
        }
    }

} // namespace Vanguard::core
