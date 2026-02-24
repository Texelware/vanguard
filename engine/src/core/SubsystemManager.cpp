#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Log.h"
#include <algorithm>
#include <unordered_set>

namespace Vanguard::core
{

    void SubsystemManager::InitializeAll()
    {
        if (m_IsInitialized)
        {
            VG_CORE_WARN("SubsystemManager already initialized!");
            return;
        }

        VG_CORE_INFO("Initializing {} subsystems...", m_Subsystems.size());

        // Build dependency graph by resolving subsystem dependencies
        ResolveDependencies();

        // Perform topological sort to ensure dependencies are initialized before dependents
        SortSubsystemsByDependencies();

        // Initialize each subsystem in dependency order to avoid initialization failures
        for (auto& subsystem : m_Subsystems)
        {
            VG_CORE_INFO("Initializing subsystem: {}", subsystem->GetSubsystemName());
            subsystem->Initialize();
            subsystem->SetInitialized(true);
        }

        m_IsInitialized = true;
        VG_CORE_INFO("All subsystems initialized successfully!");

        // Second pass: PostInitialize — safe to access any other subsystem now
        VG_CORE_INFO("Running post-initialization pass...");
        for (auto& subsystem : m_Subsystems)
        {
            if (subsystem->IsInitialized())
            {
                subsystem->PostInitialize(this);
            }
        }
        VG_CORE_INFO("Post-initialization complete.");
    }

    void SubsystemManager::TickAll(float DeltaTime)
    {
        // Tick all subsystems in priority order
        for (auto& subsystem : m_Subsystems)
        {
            if (subsystem->IsInitialized())
            {
                subsystem->Tick(DeltaTime);
            }
        }
    }

    void SubsystemManager::BroadcastEvent(Event& e)
    {
        // Broadcast event to all initialized subsystems
        for (auto& subsystem : m_Subsystems)
        {
            if (subsystem->IsInitialized() && !e.Handled)
            {
                subsystem->OnEvent(e);
            }
        }
    }

    void SubsystemManager::ShutdownAll()
    {
        if (!m_IsInitialized)
        {
            VG_CORE_WARN("SubsystemManager not initialized, skipping shutdown");
            return;
        }

        VG_CORE_INFO("Shutting down {} subsystems...", m_Subsystems.size());

        // Shutdown in reverse order
        for (auto it = m_Subsystems.rbegin(); it != m_Subsystems.rend(); ++it)
        {
            auto& subsystem = *it;
            if (subsystem->IsInitialized())
            {
                VG_CORE_INFO("Shutting down subsystem: {}", subsystem->GetSubsystemName());
                subsystem->Shutdown();
                subsystem->SetInitialized(false);
            }
        }

        m_IsInitialized = false;
        VG_CORE_INFO("All subsystems shut down successfully!");
    }

    void SubsystemManager::ResolveDependencies()
    {
        VG_CORE_INFO("Resolving subsystem dependencies...");

        // Create type-to-instance lookup table for O(1) dependency resolution
        std::unordered_map<std::type_index, Subsystem*> subsystemMap;
        for (auto& subsystem : m_Subsystems)
        {
            subsystemMap[std::type_index(typeid(*subsystem))] = subsystem.get();
        }

        // Resolve dependencies for each subsystem
        for (auto& subsystem : m_Subsystems)
        {
            auto dependencies = subsystem->GetDependencies();
            
            if (!dependencies.empty())
            {
                VG_CORE_INFO("  {} requires {} dependencies", 
                    subsystem->GetSubsystemName(), dependencies.size());
            }

            for (const auto& depType : dependencies)
            {
                auto it = subsystemMap.find(depType);
                if (it != subsystemMap.end())
                {
                    // Inject resolved dependency reference into the subsystem
                    subsystem->SetDependency(depType, it->second);
                }
                else
                {
                    VG_CORE_ERROR("Subsystem '{}' depends on unregistered subsystem!", 
                        subsystem->GetSubsystemName());
                }
            }
        }
    }

    void SubsystemManager::SortSubsystemsByDependencies()
    {
        VG_CORE_INFO("Sorting subsystems by dependencies...");

        // Build adjacency list for topological sort
        std::unordered_map<Subsystem*, std::vector<Subsystem*>> adjacencyList;
        std::unordered_map<Subsystem*, int> inDegree;

        // Initialize each module's in-degree counter for topological sort
        for (auto& subsystem : m_Subsystems)
        {
            inDegree[subsystem.get()] = 0;
        }

        // Construct dependency graph edges for topological sorting
        std::unordered_map<std::type_index, Subsystem*> typeToSubsystem;
        for (auto& subsystem : m_Subsystems)
        {
            typeToSubsystem[std::type_index(typeid(*subsystem))] = subsystem.get();
        }

        for (auto& subsystem : m_Subsystems)
        {
            auto dependencies = subsystem->GetDependencies();
            for (const auto& depType : dependencies)
            {
                auto it = typeToSubsystem.find(depType);
                if (it != typeToSubsystem.end())
                {
                    VG_CORE_INFO("Dependency Edge: {} depends on {}", subsystem->GetSubsystemName(), it->second->GetSubsystemName());
                    // Dependency -> Subsystem edge
                    adjacencyList[it->second].push_back(subsystem.get());
                    inDegree[subsystem.get()]++;
                }
                else
                {
                    VG_CORE_WARN("Dependency Edge FAILED: {} depends on UNKNOWN subsystem", subsystem->GetSubsystemName());
                }
            }
        }

        // Topological sort using Kahn's algorithm
        std::vector<Ref<Subsystem>> sorted;
        std::vector<Subsystem*> queue;

        // Find all subsystems with no dependencies
        for (auto& subsystem : m_Subsystems)
        {
            if (inDegree[subsystem.get()] == 0)
            {
                queue.push_back(subsystem.get());
            }
        }

        while (!queue.empty())
        {
            Subsystem* current = queue.back();
            queue.pop_back();

            // Find and move the subsystem to sorted list
            for (auto it = m_Subsystems.begin(); it != m_Subsystems.end(); ++it)
            {
                if (it->get() == current)
                {
                    sorted.push_back(std::move(*it));
                    m_Subsystems.erase(it);
                    break;
                }
            }

            // Reduce in-degree for dependents
            for (auto* dependent : adjacencyList[current])
            {
                inDegree[dependent]--;
                if (inDegree[dependent] == 0)
                {
                    queue.push_back(dependent);
                }
            }
        }

        // Check for circular dependencies
        if (sorted.size() != m_Subsystems.size() + sorted.size())
        {
            VG_CORE_ERROR("Circular dependency detected! Subsystems left stranded:");
            for (auto& s : m_Subsystems)
            {
                VG_CORE_ERROR(" - {}", s->GetSubsystemName());
            }
        }

        // Replace with sorted list
        m_Subsystems = std::move(sorted);

        // Also sort by tick priority for subsystems with same dependency level
        std::stable_sort(m_Subsystems.begin(), m_Subsystems.end(),
            [](const Ref<Subsystem>& a, const Ref<Subsystem>& b)
            {
                return a->GetTickPriority() < b->GetTickPriority();
            });
    }

} // namespace Vanguard::core
