#pragma once

#include "Vanguard/Core/Layer.h"

namespace Vanguard::core
{
    /**
     * @brief Optional layer that shows ImGui demo window
     * Useful for development and testing
     */
    class ImGuiLayer : public Layer
    {
    public:
        ImGuiLayer();
        virtual ~ImGuiLayer() = default;

        virtual void OnAttach() override;
        virtual void OnDetach() override;
        virtual void OnUpdate(Timestep ts) override;
        virtual void OnEvent(Event &e) override;
        virtual void OnImGuiRender() override;

    private:
        bool m_ShowDemoWindow = true;
    };
}