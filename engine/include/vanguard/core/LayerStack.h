#pragma once

#include <vector>
#include <memory>
#include "Vanguard/Core/Layer.h"
#include "Vanguard/Core/Base.h"

namespace Vanguard::core
{

    class LayerStack
    {
    public:
        LayerStack();
        ~LayerStack();

        // Layers
        void PushLayer(Ref<Layer> layer);
        void PopLayer(Ref<Layer> layer);

        // Overlays
        void PushOverlay(Ref<Layer> overlay);
        void PopOverlay(Ref<Layer> overlay);

        std::vector<Ref<Layer>>::iterator begin() { return m_Layers.begin(); }
        std::vector<Ref<Layer>>::iterator end() { return m_Layers.end(); }

        std::vector<Ref<Layer>>::reverse_iterator rbegin() { return m_Layers.rbegin(); }
        std::vector<Ref<Layer>>::reverse_iterator rend() { return m_Layers.rend(); }

    private:
        std::vector<Ref<Layer>> m_Layers;
        unsigned int m_LayerInsertIndex = 0;
    };
}