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
