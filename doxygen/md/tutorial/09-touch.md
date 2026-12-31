# 9. The Touchscreen (LTouch) {#tutorial_09_page}

With CZ::LTouch there may be several fingers at once, each one with its own `id`. For each finger there's a
**down** event, some **move** events and an **up** event.

The defaults already send them to the apps, and let them move and resize their windows. This adds a gesture:
**swiping up with three fingers** maximizes the active window, and swiping down restores it.

**src/Touch.h**

```cpp
#pragma once

#include <CZ/Louvre/Seat/LTouch.h>
#include <unordered_map>

using namespace CZ;

class Touch final : public LTouch
{
public:
    using LTouch::LTouch;

    void touchDownEvent(const CZTouchDownEvent &event) override;
    void touchMoveEvent(const CZTouchMoveEvent &event) override;
    void touchUpEvent(const CZTouchUpEvent &event) override;
    void touchCancelEvent(const CZTouchCancelEvent &event) override;

private:
    float averageY() const;

    // Vertical position of each finger, from 0 (top) to 1 (bottom)
    std::unordered_map<Int32, float> m_fingers;

    // Three-finger swipe
    bool m_swiping { false };
    bool m_swipeDone { false };
    float m_swipeStart { 0.f };
};
```

**src/Touch.cpp**

```cpp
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

    if (m_fingers.size() < 3)
    {
        LTouch::touchDownEvent(event);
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
```

The first two fingers were already sent to an app when the third one lands.
@ref CZ::LTouch::touchCancelEvent() "touchCancelEvent()" tells it to forget about them, as if they had never
been there. From then on the compositor keeps all the events until every finger is lifted.

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LTouch:
    return new Touch(params);
```

> No touchscreen? Skip this chapter: nothing else depends on it. Touchpad gestures don't go
> through here, see CZ::LPointer::pointerSwipeBeginEvent().

Next: @ref tutorial_10_page
