#pragma once

#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Core/Base.h"
#include <vector>
#include <memory>
#include <algorithm>

namespace Vanguard::core
{
    /**
     * @brief Manages all engine subsystems
     * 
     * Responsible for:
     * - Registering subsystems
     * - Initializing subsystems in dependency order
     * - Ticking all subsystems in priority order
     * - Shutting down subsystems in reverse order
     */
    class SubsystemManager
    {
    public:
        SubsystemManager() = default;
        ~SubsystemManager() = default;

        /**
         * @brief Register a subsystem with the manager
         * @tparam T Subsystem type (must inherit from Subsystem)
         * @tparam Args Constructor arguments
         * @return Pointer to the created subsystem
         */
        template<typename T, typename... Args>
        T* RegisterSubsystem(Args&&... args)
        {
            static_assert(std::is_base_of<Subsystem, T>::value, "T must inherit from Subsystem");
            
            auto subsystem = CreateRef<T>(std::forward<Args>(args)...);
            T* rawPtr = subsystem.get();
            m_Subsystems.push_back(std::move(subsystem));
            
            return rawPtr;
        }

        /**
         * @brief Get a subsystem by type
         * @tparam T Subsystem type
         * @return Pointer to subsystem or nullptr if not found
         */
        template<typename T>
        T* GetSubsystem()
        {
            for (auto& subsystem : m_Subsystems)
            {
                T* casted = dynamic_cast<T*>(subsystem.get());
                if (casted)
                    return casted;
            }
            return nullptr;
        }

        /**
         * @brief Initialize all registered subsystems
         * Subsystems are initialized in priority order
         */
        void InitializeAll();

        /**
         * @brief Tick all subsystems
         * @param DeltaTime Time elapsed since last tick
         */
        void TickAll(float DeltaTime);

        /**
         * @brief Broadcast an event to all subsystems
         * Subsystems can override OnEvent() to handle events
         * @param e Event to broadcast
         */
        void BroadcastEvent(Event& e);

        /**
         * @brief Shutdown all subsystems
         * Subsystems are shutdown in reverse initialization order
         */
        void ShutdownAll();

        /**
         * @brief Get number of registered subsystems
         */
        size_t GetSubsystemCount() const { return m_Subsystems.size(); }

    private:
        std::vector<Ref<Subsystem>> m_Subsystems;
        bool m_IsInitialized = false;

        /**
         * @brief Resolve dependencies for all subsystems
         * Builds dependency map and injects dependencies into subsystems
         */
        void ResolveDependencies();

        /**
         * @brief Sort subsystems by dependencies using topological sort
         * Ensures dependencies are initialized before dependents
         */
        void SortSubsystemsByDependencies();
    };

} // namespace Vanguard::core
