# 12. Rendering (LOutput) {#tutorial_12_page}

CZ::LOutput is a screen. Until now Louvre has drawn everything: in this chapter you'll do it, and add
a border around the active window.

Each screen calls @ref CZ::LOutput::paintGL() "paintGL()" from its own thread, but only after someone calls
@ref CZ::LOutput::repaint() "repaint()": if nothing changes, nothing is drawn. That's what the
`repaintOutputs()` of the previous chapters were for. You don't need to lock anything, Louvre does it
before calling your methods.

**src/Output.h**

```cpp
#pragma once

#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Ream/Ream.h>

using namespace CZ;

class Output final : public LOutput
{
public:
    using LOutput::LOutput;

    void paintGL() override;

private:
    // Draws a surface, and everything that belongs to it
    void drawTree(RPainter *painter, LSurface *surface);
    void drawSurface(RPainter *painter, LSurface *surface);
};
```

**src/Output.cpp**

```cpp
#include "Output.h"
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Roles/LPopupRole.h>
#include <CZ/Louvre/Roles/LSessionLockRole.h>
#include <CZ/Louvre/Roles/LSubsurfaceRole.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Roles/LToplevelRole.h>
#include <CZ/Ream/RPainter.h>
#include <CZ/Ream/RPass.h>
#include <CZ/Ream/RSurface.h>

void Output::paintGL()
{
    // Draw on the image the screen will show next, using the coordinates of the compositor
    auto target { RSurface::WrapImage(image()) };
    target->setGeometry({
        .viewport = SkRect::Make(rect()),
        .dst = SkRect::Make(image()->size()),
        .transform = transform()});

    // It's all sent to the GPU when the pass is destroyed
    auto pass { target->beginPass(RPassCap_Painter) };
    RPainter *painter { pass->getPainter() };
    painter->setColor(0xFF202533);
    painter->clear();

    // Locked: show nothing but the lock screen
    if (sessionLockManager()->state() != LSessionLockManager::Unlocked)
    {
        if (sessionLockRole())
            drawTree(painter, sessionLockRole()->surface());

        return;
    }

    // From the background to the overlay, and from the bottom to the top
    for (const auto &layer : compositor()->layers())
        for (LSurface *surface : layer)
            if (!surface->parent())
                drawTree(painter, surface);
}

void Output::drawTree(RPainter *painter, LSurface *surface)
{
    // Louvre draws the cursor by itself
    if (surface->cursorRole())
        surface->requestNextFrame();

    if (!surface->mapped() || surface->cursorRole() || (surface->toplevel() && surface->toplevel()->isMinimized()))
        return;

    for (LSubsurfaceRole *child : surface->subsurfacesBelow())
        drawTree(painter, child->surface());

    drawSurface(painter, surface);

    for (LSubsurfaceRole *child : surface->subsurfacesAbove())
        drawTree(painter, child->surface());

    // Menus and dialogs
    const auto drawChildren = [&](const auto &children) {
        for (auto *child : children)
            drawTree(painter, child->surface());
    };

    if (surface->toplevel())
    {
        drawChildren(surface->toplevel()->childPopups());
        drawChildren(surface->toplevel()->childToplevels());
    }
    else if (surface->popup())
        drawChildren(surface->popup()->childPopups());
    else if (surface->layerRole())
        drawChildren(surface->layerRole()->childPopups());
}

void Output::drawSurface(RPainter *painter, LSurface *surface)
{
    const SkIRect rect { SkIRect::MakePtSize(surface->rolePos(), surface->size()) };

    RDrawImageInfo info {};
    info.image = surface->image();
    info.src = surface->srcRect();
    info.srcScale = surface->scale();
    info.srcTransform = surface->bufferTransform();
    info.dst = rect;
    painter->drawImage(info);

    // Tells the app which screens it's on, e.g. to use their scale
    for (LOutput *output : compositor()->outputs())
    {
        if (SkIRect::Intersects(output->rect(), rect))
            surface->sendOutputEnterEvent(output);
        else
            surface->sendOutputLeaveEvent(output);
    }

    // The app can draw its next frame
    surface->requestNextFrame();

    // Border around the active window
    if (surface->toplevel() && surface->toplevel()->isActivated() && !surface->toplevel()->isFullscreen())
    {
        const SkIRect window { SkIRect::MakePtSize(surface->pos(), surface->toplevel()->windowGeometry().size()) };
        SkRegion border { window.makeOutset(2, 2) };
        border.op(window, SkRegion::kDifference_Op);
        painter->setColor(0xFF4C8DFF);
        painter->drawColor(border);
    }
}
```

@ref module_ream "Ream" does the drawing: CZ::RPainter draws images and colors on the GPU, with OpenGL or Vulkan.
`setGeometry()` maps the global coordinates to pixels, so screens at any position, scaled or rotated,
need no special care.

- Surfaces form a **tree**: a window has subsurfaces, menus and dialogs, and those may have their own. They
  must be drawn in the same order Louvre uses for the input.
- @ref CZ::LSurface::requestNextFrame() "requestNextFrame()" is essential: apps wait for it to draw again.
  Without it they look frozen.

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LOutput:
    return new Output(params);
```

![The active window has a border](https://i.imgur.com/CXPB49z.jpg)

It works, but it has a problem: when the cursor of the terminal blinks, the whole screen is drawn again.
Repainting only what changed is hard to do by hand, so the next chapter leaves it to Kay.

Next: @ref tutorial_13_page
