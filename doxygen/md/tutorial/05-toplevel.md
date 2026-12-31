# 5. Windows (LToplevelRole) {#tutorial_05_page}

CZ::LToplevelRole is the role of windows. This is the most important chapter: how a window changes
its size or state.

## Asking and Confirming

The content of a window is drawn by its app, so the compositor can't just resize it. Instead:

1. The compositor **configures** it: "you're maximized, and your size is 1920x1080". See
   @ref CZ::LToplevelRole::configureState() "configureState()" and
   @ref CZ::LToplevelRole::configureSize() "configureSize()".
2. The app draws an image with that size, and sends it along with a confirmation.
3. Louvre calls @ref CZ::LToplevelRole::stateChanged() "stateChanged()". **Now** the window is maximized,
   and it's time to move it to its new position.

If you moved it in the first step, you'd see the old small image in the corner of the screen for an
instant. While waiting, @ref CZ::LToplevelRole::pendingConfiguration() "pendingConfiguration()" is what
you asked for, and @ref CZ::LToplevelRole::windowState() "windowState()" what the app has confirmed.

## The Class

**src/ToplevelRole.h**

```cpp
#pragma once

#include <CZ/Louvre/Roles/LToplevelRole.h>

using namespace CZ;

class ToplevelRole final : public LToplevelRole
{
public:
    using LToplevelRole::LToplevelRole;

    // Brings the window to the front, and gives it the keyboard
    void activate();

    void setMaximized(bool maximized);
    void setFullscreen(bool fullscreen, LOutput *output = nullptr);

    // Maximized or in fullscreen
    bool fillsScreen() const noexcept { return isMaximized() || isFullscreen(); }

    // Where the window goes in the given state
    SkIRect targetRect(CZBitset<CZWindowState> state) const;

    // What the apps ask for
    void setMaximizedRequest() override               { setMaximized(true); }
    void unsetMaximizedRequest() override             { setMaximized(false); }
    void setFullscreenRequest(LOutput *out) override  { setFullscreen(true, out); }
    void unsetFullscreenRequest() override            { setFullscreen(false); }
    void activateRequest() override                   { activate(); }
    void startResizeRequest(const CZEvent &event, CZBitset<CZEdge> edges) override;

    // What the apps did
    void stateChanged(CZBitset<Changes> changes, const State &prev) override;

private:
    void changeState(CZWindowState flag, bool on, LOutput *output);
};
```

The methods ending in `Request` are called when the app asks for something, e.g. when its maximize
button is clicked. These will also be called by keyboard shortcuts in the next chapters.

## Changing the State

**src/ToplevelRole.cpp**

```cpp
#include "ToplevelRole.h"
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>
```

**src/ToplevelRole.cpp**

```cpp
void ToplevelRole::setMaximized(bool maximized)
{
    changeState(CZWinMaximized, maximized, cursor()->output());
}

void ToplevelRole::setFullscreen(bool fullscreen, LOutput *output)
{
    changeState(CZWinFullscreen, fullscreen, output ? output : cursor()->output());
}

void ToplevelRole::changeState(CZWindowState flag, bool on, LOutput *output)
{
    auto state { pendingConfiguration().windowState };

    if (state.has(flag) == on)
        return;

    // It fills the screen from now on: remember where it was
    if (!state.has(CZWinMaximized | CZWinFullscreen))
    {
        prevRect = SkIRect::MakePtSize(surface()->pos(), windowGeometry().size());
        setExclusiveOutput(output);
    }

    state.setFlag(flag, on);
    configureState(state | CZWinActivated);
    configureSize(targetRect(state).size());
}

SkIRect ToplevelRole::targetRect(CZBitset<CZWindowState> state) const
{
    const LOutput *output { exclusiveOutput() };

    if (output && state.has(CZWinFullscreen))
        return output->rect();

    if (output && state.has(CZWinMaximized))
        return output->availableGeometry().makeOffset(output->pos());

    // Opened filling the screen, so it has no previous size: 0 x 0 lets the app choose
    if (output && prevRect.isEmpty())
        return SkIRect::MakePtSize(output->pos() + SkIPoint(80, 80), {0, 0});

    return prevRect;
}
```

- The states are independent flags: a maximized window that goes to fullscreen keeps both, so it's still
  maximized when it leaves fullscreen.
- @ref CZ::LOutput::rect() "rect()" is the whole screen.
  @ref CZ::LOutput::availableGeometry() "availableGeometry()" is the part without panels, relative to the screen.
- The @ref CZ::LToplevelRole::exclusiveOutput() "exclusive output" is the only screen where the window can be
  seen. It also makes Louvre remember which one it fills.

And the last step, when the app confirms:

**src/ToplevelRole.cpp**

```cpp
void ToplevelRole::stateChanged(CZBitset<Changes> changes, const State &prev)
{
    surface()->repaintOutputs();

    if (!changes.has(StateChanged))
        return;

    const CZBitset<CZWindowState> changed { windowState() ^ prev.windowState };

    if (changed.has(CZWinActivated) && isActivated())
    {
        setMinimized(false);
        surface()->raise();
    }

    if (changed.has(CZWinMaximized | CZWinFullscreen))
    {
        // Unless it's being dragged: it follows the pointer
        if (!moveSession().isActive())
            surface()->setPos(targetRect(windowState()).topLeft());

        if (!fillsScreen())
            setExclusiveOutput(nullptr);
    }
}

void ToplevelRole::startResizeRequest(const CZEvent &event, CZBitset<CZEdge> edges)
{
    if (!fillsScreen())
        LToplevelRole::startResizeRequest(event, edges);
}
```

## Focus

The **active** window is the one the user is working with: usually its title bar has another color. There's one at
most, and Louvre deactivates the previous one. Being active is only a matter of looks: the keyboard goes
wherever @ref CZ::LKeyboard::setFocus() "LKeyboard::setFocus()" says. This changes both:

**src/ToplevelRole.cpp**

```cpp
void ToplevelRole::activate()
{
    setMinimized(false);
    configureState(pendingConfiguration().windowState | CZWinActivated);
    surface()->raise();
    seat()->keyboard()->setFocus(surface());
}
```

New windows should be activated, and some apps open them already maximized. Update `Surface.cpp`:

**src/Surface.cpp**

```cpp
#include "Surface.h"
#include "ToplevelRole.h"

void Surface::mappingChanged()
{
    // Repaints the screens, and centers the new windows
    LSurface::mappingChanged();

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
}
```

Finally, add the class to `createObjectRequest()`:

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LToplevelRole:
    return new ToplevelRole(params);
```

Now the maximize button of the windows works. To see one in fullscreen, run `foot --fullscreen`.

> Why `ToplevelRole` and not `Toplevel`? CZ::LSurface already has a constant with that name, and inside
> `Surface` the compiler would find that one first.

Next: @ref tutorial_06_page
