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

        void PushLayer(Ref<Layer> layer) { m_LayerStack.PushLayer(layer); }
        void PushOverlay(Ref<Layer> overlay) { m_LayerStack.PushOverlay(overlay); }

        void PopLayer(Ref<Layer> layer) { m_LayerStack.PopLayer(layer); }
        void PopOverlay(Ref<Layer> overlay) { m_LayerStack.PopOverlay(overlay); }

        Ref<platform::Window>& GetWindow() { return m_Window; }
        
    protected:
        bool m_Running = true;
        Ref<platform::Window> m_Window;
        LayerStack m_LayerStack;

        float m_LastFrameTime = 0.0f;
    };

}
