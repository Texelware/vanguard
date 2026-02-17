#pragma once

#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Platform/GraphicsContext.h"
#include <nvrhi/nvrhi.h> 

namespace Vanguard::core
{
    class WindowSubsystem;
    class NvrhiMessageCallback;
    class Renderer;

    class RenderingSubsystem : public Subsystem
    {
    public:
        RenderingSubsystem();
        virtual ~RenderingSubsystem();
        // Dependency declaration
        virtual std::vector<std::type_index> GetDependencies() const override;

        virtual void Initialize() override;
        virtual void Shutdown() override;
        virtual void Tick(float DeltaTime) override;
        
        void BeginFrame();
        void EndFrame();

        virtual const char* GetSubsystemName() const override { return "RenderingSubsystem"; }

        nvrhi::IDevice* GetDevice() const { return m_NvrhiDevice; }
        platform::GraphicsContext* GetGraphicsContext() const { return m_GraphicsContext.get(); }
        
        Renderer* GetRenderer() const { return m_Renderer.get(); }

    private:
        // Handle window resize events
        void OnWindowResized(uint32_t width, uint32_t height);
        void ProcessPendingResize();
    
        WindowSubsystem* m_WindowSubsystem = nullptr;
        Scope<platform::GraphicsContext> m_GraphicsContext;
        nvrhi::DeviceHandle m_NvrhiDevice;
        std::unique_ptr<NvrhiMessageCallback> m_MessageCallback;
        std::unique_ptr<Renderer> m_Renderer;
        
        // Deferred resize to prevent mid-frame resizing
        bool m_ResizePending = false;
        bool m_InFrame = false;
        uint32_t m_PendingWidth = 0;
        uint32_t m_PendingHeight = 0;
        
    };
}
