#pragma once

#include <memory>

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

    protected:
        std::unique_ptr<platform::Window> m_Window;
    };

}