# 7. The Keyboard (LKeyboard) {#tutorial_07_page}

CZ::LKeyboard sends the keys to the surface with focus. The compositor sees them first, so it can keep
some for its own shortcuts:

| Shortcut | Action |
|---|---|
| Alt + Return | Opens a terminal |
| Alt + Q | Closes the window |
| Alt + M | Maximizes or restores it |
| Alt + F | Fullscreen |
| Alt + H | Hides (minimizes) it |
| Alt + Tab | Next window, also the hidden ones |
| Ctrl + Shift + Esc | Quits |

They use Alt and not the Super key because your desktop probably takes the latter when nested.

**src/Keyboard.h**

```cpp
#pragma once

#include <CZ/Louvre/Seat/LKeyboard.h>
#include <unordered_set>

using namespace CZ;

class Keyboard final : public LKeyboard
{
public:
    using LKeyboard::LKeyboard;

    void keyEvent(const CZKeyboardKeyEvent &event) override;

private:
    // Returns true if the key is one of the compositor's shortcuts
    bool handleShortcut(const CZKeyboardKeyEvent &event);

    // Keys of shortcuts that are still pressed
    std::unordered_set<UInt32> m_shortcutKeys;
};
```

**src/Keyboard.cpp**

```cpp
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
```

- An app only gets a key if you call @ref CZ::LKeyboard::sendKeyEvent() "sendKeyEvent()".
- `LKeyboard::keyEvent()` isn't called, so the default shortcuts, such as F1, are gone.
- While the session is locked, only quitting is allowed. A real desktop shouldn't allow that either:
  anyone could leave the lock screen.

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LKeyboard:
    return new Keyboard(params);
```

Next: @ref tutorial_08_page
