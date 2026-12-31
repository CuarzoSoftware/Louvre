# 8. The Pointer (LPointer) {#tutorial_08_page}

CZ::LPointer handles the mouse and the touchpad. Its default implementation already does a lot: it moves
the cursor, sends the events to the surface under it, raises the clicked windows, and moves or resizes
them when they're dragged from their borders. This chapter adds:

- **Alt + left button**: moves a window from anywhere.
- **Alt + right button**: resizes it from the closest corner.
- Dragging a maximized window restores its size.

## Sessions

Moving a window is a **session** (CZ::LToplevelMoveSession): it starts with a button pressed, is updated
each time the pointer moves, and stops when the button is released. Resizing works the same way with
CZ::LToplevelResizeSession. The default `pointerMoveEvent()` updates the active ones, so you only
have to start and stop yours.

**src/Pointer.h**

```cpp
#pragma once

#include "ToplevelRole.h"
#include <CZ/Core/CZWeak.h>
#include <CZ/Louvre/Seat/LPointer.h>

using namespace CZ;

class Pointer final : public LPointer
{
public:
    using LPointer::LPointer;

    void pointerMoveEvent(const CZPointerMoveEvent &event) override;
    void pointerButtonEvent(const CZPointerButtonEvent &event) override;

private:
    bool grabWindow(const CZPointerButtonEvent &event);

    // Window being moved or resized with Alt, and the button that does it
    CZWeak<ToplevelRole> m_window;
    UInt32 m_button { 0 };
};
```

**src/Pointer.cpp**

```cpp
#include "Pointer.h"
#include <CZ/Core/Events/CZPointerButtonEvent.h>
#include <CZ/Core/Events/CZPointerMoveEvent.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LSeat.h>

static SkIPoint CursorPos()
{
    return SkIPoint(cursor()->pos().x(), cursor()->pos().y());
}

void Pointer::pointerButtonEvent(const CZPointerButtonEvent &event)
{
    if (event.pressed && grabWindow(event))
        return;

    if (!event.pressed && event.button == m_button)
    {
        m_button = 0;

        if (m_window)
        {
            m_window->moveSession().stop();
            m_window->resizeSession().stop();
            m_window.reset();
        }

        return;
    }

    LPointer::pointerButtonEvent(event);
}

bool Pointer::grabWindow(const CZPointerButtonEvent &event)
{
    if (m_button || !seat()->keyboard()->isKeyCodePressed(KEY_LEFTALT) ||
        sessionLockManager()->state() != LSessionLockManager::Unlocked)
        return false;

    const SkIPoint pos { CursorPos() };
    auto *window { ToplevelRole::At(pos) };

    if (!window || window->isFullscreen())
        return false;

    if (event.button == BTN_LEFT)
        window->moveSession().start(event, pos);
    else if (event.button == BTN_RIGHT && !window->fillsScreen())
    {
        // The corner closest to the pointer
        const SkIPoint local { pos - window->surface()->pos() };
        CZBitset<CZEdge> edges;
        edges.add(local.x() < window->windowGeometry().width() / 2 ? CZEdgeLeft : CZEdgeRight);
        edges.add(local.y() < window->windowGeometry().height() / 2 ? CZEdgeTop : CZEdgeBottom);
        window->resizeSession().start(event, edges, pos);
    }
    else
        return false;

    window->activate();
    m_window.reset(window);
    m_button = event.button;
    return true;
}

void Pointer::pointerMoveEvent(const CZPointerMoveEvent &event)
{
    // A copy, since restoreDragged() changes the list
    const auto sessions { seat()->toplevelMoveSessions() };

    for (LToplevelMoveSession *session : sessions)
        if (!session->triggeringEvent().isTouchEvent())
            static_cast<ToplevelRole*>(session->toplevel())->restoreDragged(CursorPos());

    LPointer::pointerMoveEvent(event);
}
```

CZ::CZWeak is a pointer that becomes null when its object is destroyed: the window may be closed while it's
being dragged.

## Restoring a Dragged Window

A maximized window is as wide as the screen. When it shrinks it has to stay under the pointer, so the session
is started again from its new position:

**src/ToplevelRole.h**

```cpp
// Restores a maximized window that's being dragged, under the pointer or finger
void restoreDragged(SkIPoint point);

// The window at the given point, or the one the popup there belongs to. It may be null
static ToplevelRole *At(SkIPoint point);
```

**src/ToplevelRole.cpp**

```cpp
void ToplevelRole::restoreDragged(SkIPoint point)
{
    if (!pendingConfiguration().windowState.has(CZWinMaximized) || isFullscreen())
        return;

    // The session moves the window relative to where it was when it started: start it again
    const auto event { moveSession().triggeringEvent().copy() };
    moveSession().stop();
    setMaximized(false);

    // Keep the same part of the title bar under the pointer
    const float ratio { float(point.x() - surface()->pos().x()) / std::max(1, windowGeometry().width()) };
    prevRect.offsetTo(point.x() - ratio * prevRect.width(), surface()->pos().y());
    surface()->setPos(prevRect.topLeft());
    moveSession().start(*event, point);
}

ToplevelRole *ToplevelRole::At(SkIPoint point)
{
    LSurface *surface { seat()->surfaceAt(point) };

    while (surface && !surface->toplevel())
        surface = surface->parent();

    return surface ? static_cast<ToplevelRole*>(surface->toplevel()) : nullptr;
}
```

It needs two more headers, `<CZ/Core/Events/CZEvent.h>` and `<algorithm>`.

Remember that the app takes a moment to confirm: `stateChanged()` doesn't move the window while there's an
active session.

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LPointer:
    return new Pointer(params);
```

Next: @ref tutorial_09_page
