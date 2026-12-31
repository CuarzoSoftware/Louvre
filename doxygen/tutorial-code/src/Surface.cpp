#include "Compositor.h"
#include "Surface.h"
#include "ToplevelRole.h"
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LSeat.h>

void Surface::mappingChanged()
{
    // Repaints the screens, and centers the new windows
    LSurface::mappingChanged();

    // A launcher that had the keyboard was closed: back to the active window
    if (!mapped() && layerRole() && seat()->activeToplevel())
        seat()->keyboard()->setFocus(seat()->activeToplevel()->surface());

    // The desktop has just opened
    if (Compositor::IsDesktop(this))
        static_cast<Compositor*>(compositor())->updateMenus();

    if (!mapped() || !toplevel())
        return;

    auto *window { static_cast<ToplevelRole*>(toplevel()) };

    if (window->fillsScreen())
        // Some apps open their window already maximized or in fullscreen
        setPos(window->targetRect(window->windowState()).topLeft());
    else
    {
        // Each new window 30 px further than the previous one, starting over every 5
        static int count { 0 };
        const int offset { count++ % 5 * 30 };
        setPos(pos() + SkIPoint(offset, offset));
    }

    window->activate();
    view.fadeIn();
}

void Surface::damageChanged()
{
    // Only what the app changed is drawn again
    view.image.addDamage(damage());
    LSurface::damageChanged();
}

void Surface::appMenuChanged()
{
    // The app has just told where its menus are
    static_cast<Compositor*>(compositor())->updateMenus();
}
