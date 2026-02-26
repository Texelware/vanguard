#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Vanguard::core
{
    class InputSubsystem;
}

namespace Vanguard::editor
{
    /**
     * @brief Free-fly editor viewport camera with mouse look and WASD movement.
     *
     * Controls:
     *  - Hold Right-Click + move mouse  → rotate (pitch / yaw)
     *  - W / A / S / D                  → move forward / left / back / right
     *  - Q / E                          → move down / up
     *  - Shift                          → speed boost
     *  - Mouse Scroll Wheel             → adjust movement speed
     *
     * The camera only processes input when the viewport is hovered,
     * preventing accidental movement while interacting with other panels.
     */
    class EditorCamera
    {
    public:
        EditorCamera();
        ~EditorCamera() = default;

        /**
         * @brief Call once per frame.  Reads input and updates View/Projection.
         * @param deltaTime   Seconds elapsed since last frame.
         * @param input       Pointer to the engine's InputSubsystem for polling.
         * @param viewportHovered  true only when the ImGui Viewport panel is hovered.
         */
        void OnUpdate(float deltaTime, core::InputSubsystem* input, bool viewportHovered);

        /**
         * @brief Process mouse scroll for zoom (move along forward vector).
         *        Works whenever viewport is hovered — no right-click required.
         * @param yOffset  Positive = scroll up (zoom in), negative = scroll down (zoom out).
         */
        void OnMouseScroll(float yOffset);

        // ────────── Getters ──────────
        const glm::mat4& GetViewMatrix()       const { return m_ViewMatrix; }
        const glm::mat4& GetProjectionMatrix() const { return m_ProjectionMatrix; }
        glm::mat4        GetViewProjection()   const { return m_ProjectionMatrix * m_ViewMatrix; }

        const glm::vec3& GetPosition() const { return m_Position; }
        float GetPitch()               const { return m_Pitch; }
        float GetYaw()                 const { return m_Yaw; }
        float GetFOV()                 const { return m_FOV; }
        float GetNearClip()            const { return m_NearClip; }
        float GetFarClip()             const { return m_FarClip; }

        // ────────── Setters ──────────
        void SetPosition(const glm::vec3& pos)  { m_Position = pos; RecalculateView(); }
        void SetFOV(float fov)                  { m_FOV = fov; RecalculateProjection(); }
        void SetNearClip(float nearClip)        { m_NearClip = nearClip; RecalculateProjection(); }
        void SetFarClip(float farClip)          { m_FarClip = farClip; RecalculateProjection(); }

        /**
         * @brief Must be called whenever the viewport panel is resized
         *        so the aspect ratio stays correct.
         */
        void SetViewportSize(float width, float height);

    private:
        void RecalculateView();
        void RecalculateProjection();
        void UpdateCameraVectors();

        // ────────── Transform ──────────
        glm::vec3 m_Position  { 0.0f, 5.0f, 25.0f };  // Default matches previous hardcoded camera
        float     m_Pitch     { 0.0f };                 // Degrees, clamped ±89
        float     m_Yaw       { -90.0f };               // Degrees, -90 = looking down -Z

        // ────────── Derived vectors ──────────
        glm::vec3 m_Forward   { 0.0f, 0.0f, -1.0f };
        glm::vec3 m_Right     { 1.0f, 0.0f,  0.0f };
        glm::vec3 m_Up        { 0.0f, 1.0f,  0.0f };

        // ────────── Matrices ──────────
        glm::mat4 m_ViewMatrix       { 1.0f };
        glm::mat4 m_ProjectionMatrix { 1.0f };

        // ────────── Projection properties ──────────
        float m_FOV          { 60.0f };
        float m_AspectRatio  { 16.0f / 9.0f };
        float m_NearClip     { 0.1f };
        float m_FarClip      { 1000.0f };

        // ────────── Movement ──────────
        float m_MoveSpeed     { 10.0f };
        float m_SprintMultiplier { 3.0f };
        float m_MouseSensitivity { 0.1f };
        float m_ScrollSpeed      { 3.0f };
        float m_PanSpeed         { 0.05f };

        // ────────── Mouse state ──────────
        bool  m_FirstMouse { true };
        bool  m_FirstPanMouse { true };
        float m_LastMouseX { 0.0f };
        float m_LastMouseY { 0.0f };
    };

} // namespace Vanguard::editor
