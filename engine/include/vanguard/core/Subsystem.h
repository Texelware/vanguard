#pragma once

#include <string>
#include <cstdint>
#include <vector>
#include <typeindex>
#include <unordered_map>
#include "Vanguard/Core/Event.h"

namespace Vanguard::core
{
    // Forward declaration
    class SubsystemManager;

    /**
     * @brief Base class for all engine subsystems
     * 
     * Subsystems are independent engine systems that can be initialized,
     * updated, and shutdown in a managed way. Each subsystem declares its
     * dependencies and tick priority.
     * 
     * Dependencies are automatically resolved by the SubsystemManager.
     * Subsystems can also handle events through OnEvent().
     */
    class Subsystem
    {
        friend class SubsystemManager;

    public:
        virtual ~Subsystem() = default;

        /**
         * @brief Initialize the subsystem
         * Called once during engine startup, after dependencies are initialized
         */
        virtual void Initialize() = 0;

        /**
         * @brief Post-initialize the subsystem
         * Called AFTER all subsystems have been initialized.
         * @param subsystemManager Pointer to the manager — use to GetSubsystem<T>() any peer.
         */
        virtual void PostInitialize(SubsystemManager* subsystemManager) {}

        /**
         * @brief Shutdown the subsystem
         * Called once during engine shutdown, before dependents are shutdown
         */
        virtual void Shutdown() = 0;

        /**
         * @brief Update the subsystem
         * Called every frame during the engine tick
         * @param DeltaTime Time elapsed since last tick in seconds
         */
        virtual void Tick(float DeltaTime) {}

        /**
         * @brief Handle engine events
         * Called when events are broadcasted to subsystems
         * Override to handle specific event types
         * @param e Event to handle
         */
        virtual void OnEvent(Event& e) {}

        /**
         * @brief Get the tick priority for this subsystem
         * Lower numbers tick first. Use for ordering subsystems.
         * @return Priority value (0-1000, default 500)
         */
        virtual int32_t GetTickPriority() const { return 500; }

        /**
         * @brief Get the name of this subsystem for debugging
         */
        virtual const char* GetSubsystemName() const = 0;

        /**
         * @brief Get the list of subsystem dependencies
         * Override to declare dependencies on other subsystems
         * @return Vector of type_index for required subsystems
         */
        virtual std::vector<std::type_index> GetDependencies() const { return {}; }

        /**
         * @brief Check if subsystem is currently initialized
         */
        bool IsInitialized() const { return m_IsInitialized; }

        /**
         * @brief Set initialized state (used by SubsystemManager)
         */
        void SetInitialized(bool initialized) { m_IsInitialized = initialized; }

    protected:
        /**
         * @brief Get a dependency subsystem by type (type-safe)
         * Call this in Initialize() to get your dependencies
         * @tparam T Subsystem type
         * @return Pointer to subsystem or nullptr if not found
         */
        template<typename T>
        T* GetDependency()
        {
            auto it = m_ResolvedDependencies.find(std::type_index(typeid(T)));
            if (it != m_ResolvedDependencies.end())
            {
                return static_cast<T*>(it->second);
            }
            return nullptr;
        }

        /**
         * @brief Require a dependency (convenience for declaring dependencies)
         * Use in GetDependencies() override
         */
        template<typename T>
        static std::type_index DependsOn()
        {
            return std::type_index(typeid(T));
        }

    private:
        bool m_IsInitialized = false;
        
        // Dependencies resolved by SubsystemManager
        std::unordered_map<std::type_index, Subsystem*> m_ResolvedDependencies;

        /**
         * @brief Internal: Set a resolved dependency (called by SubsystemManager)
         */
        void SetDependency(std::type_index type, Subsystem* subsystem)
        {
            m_ResolvedDependencies[type] = subsystem;
        }
    };

} // namespace Vanguard::core
