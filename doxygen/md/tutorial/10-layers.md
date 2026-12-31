# 10. The Desktop, the Top Bar and the Dock {#tutorial_10_page}

## Layers

Desktops, panels, docks and launchers are normal apps. They use a protocol called **wlr-layer-shell** to
say in which layer they go, and to which edge of the screen they're attached:

| Layer | Used by |
|---|---|
| CZ::LLayerOverlay | The top bar (Firmament), the dock (Shelf) and the launcher (Launchpad) |
| CZ::LLayerTop | Panels made for other compositors |
| CZ::LLayerMiddle | Windows |
| CZ::LLayerBottom | Widgets |
| CZ::LLayerBackground | The desktop (Desk): the wallpaper and its icons |

A panel can also reserve its space (its **exclusive zone**). Louvre subtracts it from
@ref CZ::LOutput::availableGeometry() "availableGeometry()", so maximized windows already avoid it.

All of that works by default, so just open them. Change `initialized()`:

**src/Compositor.cpp**

```cpp
void Compositor::initialized() noexcept
{
    // Loads the cursors, and turns on the screens, one next to the other
    LCompositor::initialized();

    // The desktop, the top bar and the dock are apps
    LLauncher::launch("cz-desk");
    LLauncher::launch("cz-firmament");
    LLauncher::launch("cz-shelf");
}
```

And add a shortcut for the launcher in `Keyboard.cpp`, **Alt + D**:

**src/Keyboard.cpp**

```cpp
case XKB_KEY_d:
    LLauncher::launch("cz-launchpad");
    return true;
```

These apps talk to each other through D-Bus, and there can only be one of each per session. To run your compositor
nested inside the Cuarzo desktop, which already has them, give it a D-Bus session of its own from now on:

```bash
$ dbus-run-session ./build/my-compositor
```

![Desk, Firmament and Shelf, with Levels Pro](https://i.imgur.com/HaUVVXz.jpg)

The dock already works: it lists the open windows, and can activate, minimize and close them. It does it through another
protocol (**wlr-foreign-toplevel-management**), and Louvre calls the same methods of `ToplevelRole` as when the app
asks for it.

There are a few details to fix.

## Fullscreen Windows

The bar and the dock are above the windows, so they would cover the ones in fullscreen. Move them out of
the screen by overriding the position of their role:

**src/LayerRole.h**

```cpp
#pragma once

#include <CZ/Louvre/Roles/LLayerRole.h>

using namespace CZ;

class LayerRole final : public LLayerRole
{
public:
    using LLayerRole::LLayerRole;

    SkIPoint rolePos() const override;
};
```

**src/LayerRole.cpp**

```cpp
#include "LayerRole.h"
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Roles/LToplevelRole.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <ranges>

// Whether the window at the top of the screen is in fullscreen
static bool ShowsFullscreen(LOutput *output)
{
    for (LSurface *surface : compositor()->layers()[LLayerMiddle] | std::views::reverse)
    {
        LToplevelRole *window { surface->toplevel() };

        if (!window || !surface->mapped() || surface->parent() || window->isMinimized())
            continue;

        if (SkIRect::Intersects(output->rect(), SkIRect::MakePtSize(surface->pos(), window->windowGeometry().size())))
            return window->isFullscreen();
    }

    return false;
}

SkIPoint LayerRole::rolePos() const
{
    const SkIPoint pos { LLayerRole::rolePos() };

    // The ones that reserve space (the top bar and the dock) leave while there is a fullscreen window
    if (exclusiveZone().size() > 0 && exclusiveOutput() && ShowsFullscreen(exclusiveOutput()))
        return pos - SkIPoint(0, 100000);

    return pos;
}
```

Every role has a @ref CZ::LBaseSurfaceRole::rolePos() "rolePos()": the position where the surface is actually
shown. Since both the rendering and the input use it, the hidden dock can't be clicked either.

## Keyboard Focus

Launchpad takes the keyboard while it's open. When it closes, give it back to the active window. In
`Surface::mappingChanged()`, before checking if it's a window:

**src/Surface.cpp**

```cpp
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LSeat.h>
```

**src/Surface.cpp**

```cpp
// A launcher that had the keyboard was closed: back to the active window
if (!mapped() && layerRole() && seat()->activeToplevel())
    seat()->keyboard()->setFocus(seat()->activeToplevel()->surface());
```

## Menus

Menus are popups (CZ::LPopupRole). Apps say where they'd like to open them, and Louvre finds a position
that fits in the @ref CZ::LPopupRole::setBounds() "bounds" you choose. By default that's the whole screen. This leaves
out the top bar and the dock:

**src/PopupRole.h**

```cpp
#pragma once

#include <CZ/Louvre/Roles/LPopupRole.h>

using namespace CZ;

class PopupRole final : public LPopupRole
{
public:
    using LPopupRole::LPopupRole;

    void configureRequest() override;
};
```

**src/PopupRole.cpp**

```cpp
#include "PopupRole.h"
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LOutput.h>

void PopupRole::configureRequest()
{
    LOutput *output { cursor()->output() };

    if (!output)
        return LPopupRole::configureRequest();

    // Its first image will have the scale of this screen
    surface()->sendOutputEnterEvent(output);

    // Inside the screen, and not over the panels
    setBounds(output->availableGeometry().makeOffset(output->pos()));
    configureRect(calculateUnconstrainedRect());
}
```

And add both classes:

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LLayerRole:
    return new LayerRole(params);
case LFactoryObject::Type::LPopupRole:
    return new PopupRole(params);
```

> Any app can use this protocol, even to cover the whole screen. To choose which ones can, see
> CZ::LCompositor::globalsFilter().

Next: @ref tutorial_11_page
