#include <iostream>
#include "Vanguard/Core/Engine.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::core
{

    void Engine::initialize()
    {
        // Initialize the logging system
        Log::Init();

        VG_CORE_INFO("Engine initialized.");
    }

    void Engine::shutdown()
    {
        VG_CORE_INFO("Engine shutdown.");
    }

}
