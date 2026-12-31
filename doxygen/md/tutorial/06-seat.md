# 6. The Seat (LSeat) {#tutorial_06_page}

CZ::LSeat has the input devices and the screens, and tells when they're plugged and unplugged. This class
fixes three things that any desktop is expected to do.

**src/Seat.h**

```cpp
#pragma once

#include <CZ/Louvre/Seat/LSeat.h>

using namespace CZ;

class Seat final : public LSeat
{
public:
    using LSeat::LSeat;

    void inputDevicePlugged(std::shared_ptr<CZInputDevice> device) override;
    void outputUnplugged(LOutput *output) override;
    void activeToplevelChanged(LToplevelRole *prev) noexcept override;
};
```

**src/Seat.cpp**

```cpp
#include "Seat.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTimer.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <libinput.h>
#include <ranges>

void Seat::inputDevicePlugged(std::shared_ptr<CZInputDevice> device)
{
    // Only in a TTY: nested, the devices belong to the parent compositor
    if (device->nativeHandleType != CZInputDevice::NativeHandleType::Libinput)
        return;

    // Tap to click. Devices other than touchpads ignore it
    libinput_device_config_tap_set_enabled(device->nativeHandle.libinput, LIBINPUT_CONFIG_TAP_ENABLED);
}

void Seat::outputUnplugged(LOutput *output)
{
    // Turns it off, and puts the other screens one next to the other
    LSeat::outputUnplugged(output);

    if (compositor()->outputs().empty())
        return;

    // Bring back the windows that were on it
    for (LSurface *surface : compositor()->surfaces())
    {
        auto *window { static_cast<ToplevelRole*>(surface->toplevel()) };

        if (!window)
            continue;

        const auto rect { SkIRect::MakePtSize(surface->pos(), window->windowGeometry().size()) };

        if (window->exclusiveOutput() == output || !compositor()->mostIntersectedOutput(rect))
            window->moveToOutput(compositor()->outputs().front());
    }
}

void Seat::activeToplevelChanged(LToplevelRole *prev) noexcept
{
    CZ_UNUSED(prev)

    if (activeToplevel())
        return;

    // The active window was closed or minimized: activate the next one, once this event is handled
    CZTimer::OneShot(0, [this](CZTimer*) {
        if (activeToplevel())
            return;

        // Windows are in the middle layer, from the bottom to the top
        for (LSurface *surface : compositor()->layers()[LLayerMiddle] | std::views::reverse)
        {
            if (surface->mapped() && surface->toplevel() && !surface->parent() && !surface->toplevel()->isMinimized())
            {
                static_cast<ToplevelRole*>(surface->toplevel())->activate();
                return;
            }
        }
    });
}
```

- **Tap to click.** From a TTY Louvre reads the devices with
  [libinput](https://wayland.freedesktop.org/libinput/doc/latest/api/), and its options are changed with its
  own functions.
- **Unplugged screens.** Windows would stay where nobody can see them, so they're moved to another
  screen.
- **Closed windows.** Nothing would have the keyboard. The next window in the stack is activated.
  A timer of 0 ms runs the function right after the current event: the window is still being closed.

CZ::LCompositor::surfaces() has all the surfaces, in the order they were created.
CZ::LCompositor::layers() has them in the order they're **shown**, see
@ref tutorial_10_page. Windows are in the middle one.

Add the new method to `ToplevelRole`, and declare it in its header:

**src/ToplevelRole.h**

```cpp
// To the given screen, keeping its state
void moveToOutput(LOutput *output);
```

**src/ToplevelRole.cpp**

```cpp
void ToplevelRole::moveToOutput(LOutput *output)
{
    if (fillsScreen())
    {
        setExclusiveOutput(output);
        configureSize(targetRect(windowState()).size());
        surface()->setPos(targetRect(windowState()).topLeft());
    }
    else
        surface()->setPos(output->pos() + output->availableGeometry().topLeft() + SkIPoint(80, 80));
}
```

libinput is a new dependency:

**meson.build**

```meson
dependencies = [
    dependency('cz-louvre'),
    dependency('libinput')]
```

And as always, add the class to `createObjectRequest()`:

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LSeat:
    return new Seat(params);
```

Next: @ref tutorial_07_page
