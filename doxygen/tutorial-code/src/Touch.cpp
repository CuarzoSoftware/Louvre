#include "Compositor.h"
#include "Decoration.h"
#include "ToplevelRole.h"
#include "Touch.h"
#include <CZ/Core/Events/CZTouchCancelEvent.h>
#include <CZ/Core/Events/CZTouchDownEvent.h>
#include <CZ/Core/Events/CZTouchMoveEvent.h>
#include <CZ/Core/Events/CZTouchUpEvent.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>

void Touch::touchDownEvent(const CZTouchDownEvent &event)
{
    m_fingers[event.id] = event.pos.y();

    if (m_swiping)
        return;

    const SkPoint pos { toGlobal(outputFor(event.device.get()), event.pos) };
    const SkIPoint point(pos.x(), pos.y());

    if (static_cast<Compositor*>(compositor())->scene->captureDialog.click(point))
        return;

    if (m_fingers.size() < 3)
    {
        LTouch::touchDownEvent(event);

        if (auto *decoration = Decoration::At(point))
        {
            decoration->window()->activate();

            if (decoration->press(point))
                decoration->window()->moveSession().start(event, point);
            else
                decoration->release(point);
        }

        return;
    }

    // Third finger: the app forgets about the other two, the swipe is for the compositor
    LTouch::touchCancelEvent(CZTouchCancelEvent());
    m_swiping = true;
    m_swipeDone = false;
    m_swipeStart = averageY();
}

void Touch::touchMoveEvent(const CZTouchMoveEvent &event)
{
    m_fingers[event.id] = event.pos.y();

    if (!m_swiping)
    {
        // A maximized window dragged with a finger
        const auto sessions { seat()->toplevelMoveSessions() };
        const SkPoint point { toGlobal(outputFor(event.device.get()), event.pos) };

        for (LToplevelMoveSession *session : sessions)
            if (session->triggeringEvent().isTouchEvent() && GetTouchEventId(session->triggeringEvent()) == event.id)
                static_cast<ToplevelRole*>(session->toplevel())->restoreDragged(SkIPoint(point.x(), point.y()));

        LTouch::touchMoveEvent(event);
        return;
    }

    // Up: maximize. Down: restore. After 10% of the screen
    const float distance { averageY() - m_swipeStart };
    auto *active { static_cast<ToplevelRole*>(seat()->activeToplevel()) };

    if (!m_swipeDone && active && std::abs(distance) > 0.1f)
    {
        active->setMaximized(distance < 0.f);
        m_swipeDone = true;
    }
}

void Touch::touchUpEvent(const CZTouchUpEvent &event)
{
    m_fingers.erase(event.id);

    // The swipe ends once every finger is lifted
    if (!m_swiping)
        LTouch::touchUpEvent(event);
    else if (m_fingers.empty())
        m_swiping = false;
}

void Touch::touchCancelEvent(const CZTouchCancelEvent &event)
{
    m_fingers.clear();
    m_swiping = false;
    LTouch::touchCancelEvent(event);
}

float Touch::averageY() const
{
    float sum { 0.f };

    for (const auto &[id, y] : m_fingers)
        sum += y;

    return sum / m_fingers.size();
}
