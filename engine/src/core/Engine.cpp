#include "Vanguard/Core/Engine.h"
#include "Vanguard/Core/Log.h"
#include "Vanguard/Core/EventDispatcher.h"
#include "Vanguard/Core/Events/WindowEvent.h"
#include "Vanguard/Core/Time.h"
#include "Vanguard/Core/Modules/CoreModule.h"
#include "Vanguard/Core/Subsystems/WindowSubsystem.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/Subsystems/RenderingSubsystem.h"

namespace Vanguard::core
{

    Engine::Engine()
    {
        // Initialize logging system before any other components for debug output
        Log::Init();
        VG_CORE_INFO("=== Vanguard Engine Starting ===");
    }

    Engine::~Engine()
    {
        Shutdown();
    }

    void Engine::Initialize()
    {
        VG_CORE_INFO("Initializing Engine...");

        // Register all engine modules (CoreModule, etc.)
        RegisterModules();

        // Load all modules, allowing them to register their subsystems
        m_ModuleManager.LoadAllModules(&m_SubsystemManager);

        // Register any additional subsystems not provided by modules
        RegisterSubsystems();

        // Initialize all subsystems with automatic dependency resolution
        m_SubsystemManager.InitializeAll();

        // Cache frequently accessed subsystem references for performance
        m_WindowSubsystem = m_SubsystemManager.GetSubsystem<WindowSubsystem>();
        m_InputSubsystem = m_SubsystemManager.GetSubsystem<InputSubsystem>();
        m_RenderingSubsystem = m_SubsystemManager.GetSubsystem<RenderingSubsystem>();

        // Bind the engine's event handler to the window for event propagation
        if (m_WindowSubsystem)
        {
            m_WindowSubsystem->GetWindow()->SetEventCallback(
                [this](Event& e) { this->OnEvent(e); }
            );
        }

        VG_CORE_INFO("Engine initialized successfully!");
    }

    void Engine::RegisterModules()
    {
        VG_CORE_INFO("Registering engine modules...");
        // Core module is essential, so we strictly register it here
        m_ModuleManager.RegisterModule<CoreModule>();
    }

    void Engine::RegisterSubsystems()
    {
        // CoreModule registers subystems
    }

    void Engine::Run()
    {
        VG_CORE_INFO("=== Engine Loop Starting ===");

        while (m_Running)
        {
            // Calculate delta time
            float time = Time::GetTime();
            float deltaTime = time - m_LastFrameTime;
            m_LastFrameTime = time;

            // === UPDATE PHASE ===
            
            // Custom game logic (override in derived class)
            OnUpdate(deltaTime);

            if (m_RenderingSubsystem)
            {
                m_RenderingSubsystem->BeginFrame();
            }

            // Tick all subsystems (UI rendering happens in UISubsystem::Tick)
            m_SubsystemManager.TickAll(deltaTime);

            if (m_RenderingSubsystem)
            {
                m_RenderingSubsystem->EndFrame();
            }
        }

        VG_CORE_INFO("=== Engine Loop Ended ===");
    }

    void Engine::Shutdown()
    {
        VG_CORE_INFO("Shutting down Engine...");

        // Shutdown all subsystems in reverse order
        m_SubsystemManager.ShutdownAll();

        // Unload all modules
        m_ModuleManager.UnloadAllModules();

        // Clear subsystem references
        m_WindowSubsystem = nullptr;
        m_InputSubsystem = nullptr;
        m_RenderingSubsystem = nullptr;

        VG_CORE_INFO("=== Vanguard Engine Shutdown Complete ===");
    }

    void Engine::OnEvent(Event& e)
    {
        // Log all events for debugging (comment out in production)
        // VG_CORE_INFO(e.ToString());
        
        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowCloseEvent>([this](WindowCloseEvent& e) {
            m_Running = false;
            return true;
        });

        // Broadcast event to all subsystems
        m_SubsystemManager.BroadcastEvent(e);
        
        // Custom callback
        if (m_EventCallback)
        {
            m_EventCallback(e);
        }
    }

} // namespace Vanguard::core
