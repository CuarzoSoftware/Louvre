#include "Compositor.h"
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

        if (m_pressed)
        {
            m_pressed->release(CursorPos());
            m_pressed.reset();
            compositor()->repaintAllOutputs();
        }

        if (m_window)
        {
            m_window->moveSession().stop();
            m_window->resizeSession().stop();
            m_window.reset();
        }

        return;
    }

    LPointer::pointerButtonEvent(event);

    // On the desktop: no window is the active one
    if (LToplevelRole *active = seat()->activeToplevel(); active && event.pressed && Compositor::IsDesktop(focus()))
        active->configureState(active->pendingConfiguration().windowState & ~CZWinActivated);
}

bool Pointer::grabWindow(const CZPointerButtonEvent &event)
{
    if (m_button || sessionLockManager()->state() != LSessionLockManager::Unlocked)
        return false;

    const SkIPoint pos { CursorPos() };

    // While the dialog is open, only it gets clicks
    if (static_cast<Compositor*>(compositor())->scene->captureDialog.click(pos))
    {
        m_button = event.button;
        return true;
    }

    // On its title bar
    if (auto *decoration = Decoration::At(pos); decoration && event.button == BTN_LEFT)
    {
        seat()->dismissPopups();
        decoration->window()->activate();

        if (decoration->press(pos))
            decoration->window()->moveSession().start(event, pos);

        m_pressed.reset(decoration);
        m_window.reset(decoration->window());
        m_button = event.button;
        return true;
    }

    // Or anywhere, with Alt
    if (!seat()->keyboard()->isKeyCodePressed(KEY_LEFTALT))
        return false;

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

    // The buttons show their symbols with the pointer over the title bar
    if (auto *decoration = Decoration::At(CursorPos()); decoration != m_hovered)
    {
        if (m_hovered)
            m_hovered->hovered = false;

        if (decoration)
            decoration->hovered = true;

        m_hovered.reset(decoration);
        compositor()->repaintAllOutputs();
    }
}
