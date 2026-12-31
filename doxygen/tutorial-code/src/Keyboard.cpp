#include "Keyboard.h"
#include "ToplevelRole.h"
#include <CZ/Core/Events/CZKeyboardKeyEvent.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLauncher.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <linux/input-event-codes.h>

void Keyboard::keyEvent(const CZKeyboardKeyEvent &event)
{
    // The apps get neither the press nor the release of a shortcut
    if (event.isPressed && handleShortcut(event))
        m_shortcutKeys.insert(event.code);
    else if (event.isPressed || !m_shortcutKeys.erase(event.code))
        sendKeyEvent(event);
}

bool Keyboard::handleShortcut(const CZKeyboardKeyEvent &event)
{
    if (event.code == KEY_ESC && isKeyCodePressed(KEY_LEFTCTRL) && isKeyCodePressed(KEY_LEFTSHIFT))
    {
        compositor()->finish();
        return true;
    }

    if (!isKeyCodePressed(KEY_LEFTALT) || sessionLockManager()->state() != LSessionLockManager::Unlocked)
        return false;

    auto *active { static_cast<ToplevelRole*>(seat()->activeToplevel()) };

    // The symbol depends on the keyboard layout, unlike the code
    switch (xkb_keysym_to_lower(keySymbol(event.code)))
    {
    case XKB_KEY_Return:
        LLauncher::launch("foot");
        return true;
    case XKB_KEY_d:
        LLauncher::launch("cz-launchpad");
        return true;
    case XKB_KEY_q:
        if (active) active->close();
        return true;
    case XKB_KEY_m:
        if (active) active->setMaximized(!active->isMaximized());
        return true;
    case XKB_KEY_f:
        if (active) active->setFullscreen(!active->isFullscreen());
        return true;
    case XKB_KEY_h:
        if (active) active->setMinimized(true);
        return true;
    case XKB_KEY_Tab:
        // Activate the window at the bottom: pressed again and again, it goes through all of them
        for (LSurface *surface : compositor()->layers()[LLayerMiddle])
        {
            if (surface->mapped() && surface->toplevel() && !surface->parent() && surface->toplevel() != active)
            {
                static_cast<ToplevelRole*>(surface->toplevel())->activate();
                break;
            }
        }
        return true;
    default:
        return false;
    }
}
