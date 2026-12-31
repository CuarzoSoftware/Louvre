#include "Compositor.h"
#include "Decoration.h"
#include "Seat.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTimer.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <libinput.h>
#include <ranges>

LSurface *Seat::surfaceAt(SkIPoint point) const noexcept
{
    // The dialog covers everything
    if (static_cast<Compositor*>(compositor())->scene->captureDialog.visible())
        return nullptr;

    // A title bar covers what's behind it
    return Decoration::At(point) ? nullptr : LSeat::surfaceAt(point);
}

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
    static_cast<Compositor*>(compositor())->updateMenus();

    // The last one is still there: the user clicked the desktop
    if (activeToplevel() || (prev && prev->surface()->mapped() && !prev->isMinimized()))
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
