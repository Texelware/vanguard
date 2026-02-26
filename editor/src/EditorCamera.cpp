#include "EditorCamera.h"
#include "Vanguard/Core/Subsystems/InputSubsystem.h"
#include "Vanguard/Core/KeyCodes.h"
#include "Vanguard/Core/MouseCodes.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>

namespace Vanguard::editor
{

    EditorCamera::EditorCamera()
    {
        UpdateCameraVectors();
        RecalculateView();
        RecalculateProjection();
    }

    void EditorCamera::OnUpdate(float deltaTime, core::InputSubsystem* input, bool viewportHovered)
    {
        if (!input)
            return;

        // ───── Right-click Look Mode ─────
        bool rightMouseDown = input->IsMouseButtonPressed(core::Mouse::ButtonRight);
        // ───── Middle-click Pan Mode ─────
        bool middleMouseDown = input->IsMouseButtonPressed(core::Mouse::ButtonMiddle);

        if (viewportHovered && (rightMouseDown || middleMouseDown))
        {
            float mouseX = input->GetMouseX();
            float mouseY = input->GetMouseY();

            if (m_FirstMouse && rightMouseDown)
            {
                // First frame of right-click: seed the "last" position
                m_LastMouseX = mouseX;
                m_LastMouseY = mouseY;
                m_FirstMouse = false;
            }
            if (m_FirstPanMouse && middleMouseDown)
            {
                // First frame of middle-click: seed the "last" position
                m_LastMouseX = mouseX;
                m_LastMouseY = mouseY;
                m_FirstPanMouse = false;
            }

            // Calculate mouse delta
            float deltaX = mouseX - m_LastMouseX;
            float deltaY = m_LastMouseY - mouseY; // Inverted: moving mouse up should be positive

            m_LastMouseX = mouseX;
            m_LastMouseY = mouseY;

            if (rightMouseDown)
            {
                // LOOK LOGIC
                // Apply sensitivity
                float lookDeltaX = deltaX * m_MouseSensitivity;
                float lookDeltaY = deltaY * m_MouseSensitivity;

                // Update Yaw and Pitch
                m_Yaw   += lookDeltaX;
                m_Pitch += lookDeltaY;

                // Clamp pitch to prevent gimbal lock / flipping
                m_Pitch = std::clamp(m_Pitch, -89.0f, 89.0f);

                // Recalculate forward/right/up from new angles
                UpdateCameraVectors();
            }
            else if (middleMouseDown)
            {
                // PAN LOGIC
                // Using deltaY as negative because mouse going up (positive deltaY) should move camera UP
                // Mouse going right (positive deltaX) should move camera LEFT (so opposite of mouse movement visually)
                // Wait, if I drag mouse right, the world should move right, which means camera moves left.
                // So camera moves in opposite direction of mouse:
                m_Position -= m_Right * (deltaX * m_PanSpeed);
                m_Position -= m_Up * (deltaY * m_PanSpeed); // deltaY is already inverted above, so minus here works to drag world.
            }

            // ───── WASD + Q/E Movement ─────
            if (rightMouseDown) // Generally only move when looking, not panning
            {
                float speed = m_MoveSpeed;

                // Sprint with Left-Shift
                if (input->IsKeyPressed(core::Key::LeftShift))
                {
                    speed *= m_SprintMultiplier;
                }

                float velocity = speed * deltaTime;

                if (input->IsKeyPressed(core::Key::W))
                    m_Position += m_Forward * velocity;
                if (input->IsKeyPressed(core::Key::S))
                    m_Position -= m_Forward * velocity;
                if (input->IsKeyPressed(core::Key::A))
                    m_Position -= m_Right * velocity;
                if (input->IsKeyPressed(core::Key::D))
                    m_Position += m_Right * velocity;
                if (input->IsKeyPressed(core::Key::E))
                    m_Position += glm::vec3(0.0f, 1.0f, 0.0f) * velocity;  // World up
                if (input->IsKeyPressed(core::Key::Q))
                    m_Position -= glm::vec3(0.0f, 1.0f, 0.0f) * velocity;  // World down
            }

            RecalculateView();
        }
        else
        {
            // Reset on release
            m_FirstMouse = true;
            m_FirstPanMouse = true;
        }
    }

    void EditorCamera::SetViewportSize(float width, float height)
    {
        if (width <= 0.0f || height <= 0.0f)
            return;

        m_AspectRatio = width / height;
        RecalculateProjection();
    }

    void EditorCamera::OnMouseScroll(float yOffset)
    {
        // Move the camera along its forward vector (zoom in/out)
        m_Position += m_Forward * yOffset * m_ScrollSpeed;
        RecalculateView();
    }

    // ──────────────────── Private ────────────────────

    void EditorCamera::UpdateCameraVectors()
    {
        float pitchRad = glm::radians(m_Pitch);
        float yawRad   = glm::radians(m_Yaw);

        glm::vec3 forward;
        forward.x = cos(yawRad) * cos(pitchRad);
        forward.y = sin(pitchRad);
        forward.z = sin(yawRad) * cos(pitchRad);

        m_Forward = glm::normalize(forward);
        m_Right   = glm::normalize(glm::cross(m_Forward, glm::vec3(0.0f, 1.0f, 0.0f)));
        m_Up      = glm::normalize(glm::cross(m_Right, m_Forward));
    }

    void EditorCamera::RecalculateView()
    {
        m_ViewMatrix = glm::lookAt(m_Position, m_Position + m_Forward, m_Up);
    }

    void EditorCamera::RecalculateProjection()
    {
        // DX12 clip space [0,1] — use RH_ZO variant so depth is correct
        m_ProjectionMatrix = glm::perspectiveRH_ZO(
            glm::radians(m_FOV),
            m_AspectRatio,
            m_NearClip,
            m_FarClip
        );
    }

} // namespace Vanguard::editor
