#include <iostream>
#include "vanguard/core/engine.h"
#include "vanguard/core/log.h"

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