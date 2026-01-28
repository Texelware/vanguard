#pragma once

#include <vector>
#include "Vanguard/Core/Layer.h"

namespace Vanguard::core
{

    class LayerStack
    {
    public:
        LayerStack();
        ~LayerStack();

        // Layers
        void PushLayer(Layer *layer);
        void PopLayer(Layer *layer);

        // Overlays
        void PushOverlay(Layer *overlay);
        void PopOverlay(Layer *overlay);

        std::vector<Layer *>::iterator begin() { return m_Layers.begin(); }
        std::vector<Layer *>::iterator end() { return m_Layers.end(); }

        std::vector<Layer *>::reverse_iterator rbegin() { return m_Layers.rbegin(); }
        std::vector<Layer *>::reverse_iterator rend() { return m_Layers.rend(); }

    private:
        std::vector<Layer *> m_Layers;
        unsigned int m_LayerInsertIndex = 0;
    };
}