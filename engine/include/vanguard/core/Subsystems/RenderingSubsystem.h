#pragma once

#include "Vanguard/Core/Base.h"
#include "Vanguard/Core/Subsystem.h"
#include "Vanguard/Platform/GraphicsContext.h"
#include "Vanguard/Core/Rendering/DrawCommand.h"
#include "Vanguard/Core/RenderPipeline.h"
#include <nvrhi/nvrhi.h>
#include <glm/glm.hpp> 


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
        virtual void PostInitialize(SubsystemManager* subsystemManager) override;
        virtual void Shutdown() override;
        virtual void Tick(float DeltaTime) override;
        
        void BeginFrame();
        // Flush + execute 3D rendering. SceneColor is ready after this.
        void EndFrame();
        // Close the DX12 command list and present to screen.
        // Call AFTER SubmitUI() so ImGui is included in the frame.
        void Present();
        
        // Rendering queues
        void SubmitMesh(const DrawCommand& cmd);
        void Flush();

        // Request a viewport/pipeline resize (safe mid-frame — deferred to next frame)
        void RequestViewportResize(int width, int height);

        virtual const char* GetSubsystemName() const override { return "RenderingSubsystem"; }

        nvrhi::IDevice* GetDevice() const { return m_NvrhiDevice; }
        platform::GraphicsContext* GetGraphicsContext() const { return m_GraphicsContext.get(); }
        
        Renderer* GetRenderer() const { return m_Renderer.get(); }

        // Set camera ViewProjection for the current frame (forwarded to Renderer → Pipeline)
        void SetViewProjection(const glm::mat4& viewProjection);

        // Set view and projection separately (needed for skybox translation-less VP)
        void SetViewMatrix(const glm::mat4& view);
        void SetProjectionMatrix(const glm::mat4& proj);

        // Set scene lights for the current frame (forwarded to Renderer → Pipeline)
        void SetSceneLights(const std::vector<LightData>& lights);

        // Set camera world position for shadow frustum centering
        void SetCameraPosition(const glm::vec3& cameraPos);

        // Set skylight (HDRI environment) data for this frame
        void SetSkylightData(const SkylightData& data);

        // Read entity ID at pixel for viewport picking (forwarded to Renderer → Pipeline)
        int ReadPixelEntityID(int x, int y);

    private:
        // Handle window resize events
        void OnWindowResized(uint32_t width, uint32_t height);
        void ProcessPendingResize();
    
        WindowSubsystem* m_WindowSubsystem = nullptr;
        Scope<platform::GraphicsContext> m_GraphicsContext;
        nvrhi::DeviceHandle m_NvrhiDevice;
        std::unique_ptr<NvrhiMessageCallback> m_MessageCallback;
        std::unique_ptr<Renderer> m_Renderer;
        
        std::vector<DrawCommand> m_DrawQueue;
        
        // Deferred resize to prevent mid-frame resizing
        bool m_ResizePending = false;
        bool m_InFrame = false;
        uint32_t m_PendingWidth = 0;
        uint32_t m_PendingHeight = 0;

        // Viewport-only deferred resize (no swapchain involved)
        bool m_ViewportResizePending = false;
        int  m_PendingViewportWidth  = 0;
        int  m_PendingViewportHeight = 0;
        
    };
}
