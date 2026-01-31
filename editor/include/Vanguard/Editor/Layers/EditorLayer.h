#pragma once

#include "Vanguard/Core/Layer.h"
#include "Vanguard/Core/Log.h"

namespace Vanguard::Editor
{

    class EditorLayer : public Vanguard::core::Layer
    {

    public:
        EditorLayer();
        virtual ~EditorLayer() = default;

        virtual void OnAttach() override;
        virtual void OnDetach() override;

        virtual void OnUpdate(core::Timestep ts) override;
        virtual void OnEvent(core::Event &e) override;

        virtual void OnImGuiRender() override;



    private:
        bool m_BlockEvents = true;
    };

}