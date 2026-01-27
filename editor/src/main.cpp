#include "Vanguard/Vanguard.h"

class EdtorApplication : public Vanguard::core::Application
{
public:
    EdtorApplication() = default;
};

int main()
{   
    Vanguard::core::Engine::initialize();

    EdtorApplication app;
    app.Run();

    Vanguard::core::Engine::shutdown();

    return 0;
}
