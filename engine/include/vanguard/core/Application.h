#pragma once

#include <memory>
#include "Vanguard/Core/Event.h"

namespace Vanguard::platform
{
    class Window;
}

namespace Vanguard::core
{

    class Application
    {

    public:
        Application();
        virtual ~Application();
        void Run();
        void OnEvent(Event &e);

    protected:
        bool m_Running = true;
        std::unique_ptr<platform::Window> m_Window;
    };

}
