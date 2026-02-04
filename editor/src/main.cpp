#include "Vanguard/Vanguard.h"
#include "Vanguard/Editor/Layers/EditorLayer.h"
#include "Vanguard/Core/Layers/ImGuiLayer.h"

class EditorApplication : public Vanguard::core::Application
{
public:
    EditorApplication()
    {
        // Editor layer
        PushOverlay(Vanguard::CreateRef<Vanguard::editor::EditorLayer>());
        // ImGui layer
        PushOverlay(Vanguard::CreateRef<Vanguard::core::ImGuiLayer>());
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
