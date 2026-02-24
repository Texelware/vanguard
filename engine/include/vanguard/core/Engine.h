#pragma once

#include "Vanguard/Core/ModuleManager.h"
#include "Vanguard/Core/SubsystemManager.h"
#include "Vanguard/Core/Event.h"
#include <functional>

namespace Vanguard::core
{
    // Forward declarations
    class WindowSubsystem;
    class InputSubsystem;
    class RenderingSubsystem;
    class UISubsystem;

    /**
     * @brief Main engine class - orchestrates all subsystems and game loop
     * 
     * Responsible for:
     * - Managing subsystem lifecycle
     * - Running the main game loop
     * - Coordinating subsystem dependencies
     * - Event distribution
     */
    class Engine
    {
    public:
        Engine();
        virtual ~Engine();

        /**
         * @brief Initialize the engine and all subsystems
         */
        virtual void Initialize();

        /**
         * @brief Run the main engine loop
         */
        void Run();

        /**
         * @brief Shutdown the engine and all subsystems
         */
        virtual void Shutdown();

        /**
         * @brief Handle engine-level events
         */
        void OnEvent(Event& e);

        /**
         * @brief Set event callback for application-level events
         */
        void SetEventCallback(std::function<void(Event&)> callback) { m_EventCallback = callback; }

        /**
         * @brief Get the subsystem manager
         */
        SubsystemManager& GetSubsystemManager() { return m_SubsystemManager; }

        /**
         * @brief Get the module manager
         */
        ModuleManager& GetModuleManager() { return m_ModuleManager; }

        /**
         * @brief Get a specific module by type
         */
        template<typename T>
        T* GetModule() { return m_ModuleManager.GetModule<T>(); }

    protected:
        /**
         * @brief Register all engine modules
         * Override this to add custom modules
         */
        virtual void RegisterModules();

        /**
         * @brief Register all engine subsystems
         * Override this to add custom subsystems (or use modules instead)
         */
        virtual void RegisterSubsystems();

        /**
         * @brief Called every frame before subsystem tick
         * Override for custom game logic
         */
        virtual void OnUpdate(float DeltaTime) {}

    protected:
        ModuleManager m_ModuleManager;
        SubsystemManager m_SubsystemManager;
        
        // Core subsystem references (for convenience)
        WindowSubsystem*    m_WindowSubsystem    = nullptr;
        InputSubsystem*     m_InputSubsystem     = nullptr;
        RenderingSubsystem* m_RenderingSubsystem = nullptr;
        UISubsystem*        m_UISubsystem        = nullptr;

        bool m_Running = true;
        float m_LastFrameTime = 0.0f;

        std::function<void(Event&)> m_EventCallback;
    };

} // namespace Vanguard::core
