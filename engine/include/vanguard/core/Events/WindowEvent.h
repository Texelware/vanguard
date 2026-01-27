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

}