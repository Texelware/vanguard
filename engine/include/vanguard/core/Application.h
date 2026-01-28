#pragma once

#include <memory>
#include "Vanguard/Core/Event.h"
#include "Vanguard/Core/LayerStack.h"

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

        void PushLayer(Layer *layer) { m_LayerStack.PushLayer(layer); }
        void PushOverlay(Layer *overlay) { m_LayerStack.PushOverlay(overlay); }

    protected:
        bool m_Running = true;
        std::unique_ptr<platform::Window> m_Window;
        LayerStack m_LayerStack;

        float m_LastFrameTime = 0.0f;
    };

}
