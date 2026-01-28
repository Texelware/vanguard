#pragma once

#include "Vanguard/Core/Event.h"
#include <sstream>

namespace Vanguard::core
{

    class WindowEvent : public Event
    {
    public:
        EVENT_CLASS_CATEGORY(EventCategory::EventCategoryApplication)
    };

    class WindowCloseEvent : public WindowEvent
    {
    public:
        WindowCloseEvent() = default;

        EVENT_CLASS_TYPE(WindowClose)
    };

    class WindowResizeEvent : public WindowEvent
    {
    public:
        WindowResizeEvent(unsigned int width, unsigned int height)
            : m_Width(width), m_Height(height) {}

        unsigned int GetWidth() const { return m_Width; }
        unsigned int GetHeight() const { return m_Height; }

        std::string ToString() const override
        {
            std::stringstream ss;
            ss << "WindowResizeEvent: " << m_Width << ", " << m_Height;
            return ss.str();
        }

        EVENT_CLASS_TYPE(WindowResize)

    private:
        unsigned int m_Width;
        unsigned int m_Height;
    };

    class WindowFocusEvent : public WindowEvent
    {
    public:
        WindowFocusEvent() = default;

        EVENT_CLASS_TYPE(WindowFocus)
    };

    class WindowLostFocusEvent : public WindowEvent
    {
    public:
        WindowLostFocusEvent() = default;

        EVENT_CLASS_TYPE(WindowLostFocus)
    };

    class WindowMovedEvent : public WindowEvent
    {
    public:
        WindowMovedEvent(int x, int y)
            : m_X(x), m_Y(y) {}

        int GetX() const { return m_X; }
        int GetY() const { return m_Y; }

        std::string ToString() const override
        {
            std::stringstream ss;
            ss << "WindowMovedEvent: " << m_X << ", " << m_Y;
            return ss.str();
        }

        EVENT_CLASS_TYPE(WindowMoved)

    private:
        int m_X, m_Y;
    };

}