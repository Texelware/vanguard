#include "Vanguard/Vanguard.h"
#include "Vanguard/Editor/Layers/EditorLayer.h"

class EditorApplication : public Vanguard::core::Application
{
public:
    EditorApplication() {
        PushLayer(Vanguard::CreateRef<Vanguard::editor::EditorLayer>());
    }
};

int main()
{   
    Vanguard::core::Engine::initialize();

    EditorApplication app;
    app.Run();


    Vanguard::core::Engine::shutdown();

    return 0;
}
