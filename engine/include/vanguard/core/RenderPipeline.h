#pragma once
#include <nvrhi/nvrhi.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include "Vanguard/Core/Rendering/DrawCommand.h"

namespace Vanguard::core {

    // Maximum number of dynamic lights supported in a single frame (forward rendering)
    static constexpr int MAX_LIGHTS = 16;

    /**
     * @brief GPU-ready light descriptor.
     * Packed to 16-byte alignment for HLSL cbuffer compatibility.
     *   Type: 0 = Directional, 1 = Point, 2 = Spot
     */
    struct LightData
    {
        glm::vec4 ColorIntensity;  // rgb = color, a = intensity
        glm::vec4 Position;        // xyz = world position (Point/Spot), w = unused
        glm::vec4 Direction;       // xyz = world direction (Directional/Spot), w = unused
        glm::vec4 Params;          // x = radius, y = innerAngleCos, z = outerAngleCos, w = type (0/1/2)

        // Shadow mapping (CPU-side only, not sent raw to GPU light cbuffer)
        glm::mat4 LightViewProj { 1.0f };   // Light-space VP matrix
        bool      CastShadows    = false;
        float     ShadowDistance  = 50.0f;   // Half-extent of shadow ortho volume
        float     ShadowBias     = 0.002f;   // Depth bias sent to pixel shader
    };

    /**
     * @brief CPU-side skylight data submitted from the scene to the render pipeline.
     */
    struct SkylightData
    {
        std::string HDRIPath;                       // Path to the .hdr file (used as cache key)
        float       Intensity = 1.0f;
        glm::vec3   Tint      = glm::vec3(1.0f);
        bool        IsValid   = false;
    };

    class RenderPipeline {
    public:
        virtual ~RenderPipeline() = default;

        virtual void Initialize(nvrhi::IDevice* device, int width, int height) = 0;
        virtual void LoadShaders(class AssetManagerSubsystem* assetManager) = 0;
        virtual void Resize(int width, int height) = 0;
        virtual void BeginFrame() = 0;
        virtual void EndFrame() = 0;
        virtual nvrhi::TextureHandle GetOutputTexture() const = 0;
        virtual void Render(const std::vector<DrawCommand>& drawQueue) = 0;

        /**
         * @brief Read the entity ID at the given pixel coordinate from the picking buffer.
         *        Returns -1 if no entity was hit or if picking is not supported.
         * @param x  Pixel X coordinate in the render target
         * @param y  Pixel Y coordinate in the render target
         */
        virtual int ReadPixelEntityID(int x, int y) { return -1; }

        /**
         * @brief Set the camera's combined View*Projection matrix for this frame.
         *        Called before Render(). If never called, pipelines should use a
         *        sensible default (identity or a static camera).
         */
        void SetViewProjection(const glm::mat4& viewProjection) { m_ViewProjection = viewProjection; }
        const glm::mat4& GetViewProjection() const { return m_ViewProjection; }

        /**
         * @brief Set the view and projection matrices separately.
         *        Used by the skybox pass to build a rotation-only VP (no translation).
         */
        void SetViewMatrix(const glm::mat4& view) { m_ViewMatrix = view; }
        void SetProjectionMatrix(const glm::mat4& proj) { m_ProjectionMatrix = proj; }
        const glm::mat4& GetViewMatrix() const { return m_ViewMatrix; }
        const glm::mat4& GetProjectionMatrix() const { return m_ProjectionMatrix; }

        /**
         * @brief Set the camera world position for this frame (used for shadow frustum centering).
         */
        void SetCameraPosition(const glm::vec3& cameraPos) { m_CameraPosition = cameraPos; }
        const glm::vec3& GetCameraPosition() const { return m_CameraPosition; }

        /**
         * @brief Upload the scene's dynamic lights for this frame.
         *        Called before Render(). Pipelines that don't support lighting can ignore this.
         */
        void SetSceneLights(const std::vector<LightData>& lights)
        {
            m_SceneLights = lights;
            if (m_SceneLights.size() > MAX_LIGHTS)
                m_SceneLights.resize(MAX_LIGHTS);
        }
        const std::vector<LightData>& GetSceneLights() const { return m_SceneLights; }

        /**
         * @brief Set skylight (HDRI environment) data for this frame.
         */
        void SetSkylightData(const SkylightData& data) { m_SkylightData = data; }
        const SkylightData& GetSkylightData() const { return m_SkylightData; }

    protected:
        glm::mat4 m_ViewProjection  { 1.0f };
        glm::mat4 m_ViewMatrix      { 1.0f };
        glm::mat4 m_ProjectionMatrix{ 1.0f };
        glm::vec3 m_CameraPosition  { 0.0f };
        std::vector<LightData> m_SceneLights;
        SkylightData m_SkylightData;
    };
}
