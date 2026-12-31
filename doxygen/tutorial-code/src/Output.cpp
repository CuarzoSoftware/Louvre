#include "Compositor.h"
#include "Output.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZCore.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Ream/RSurface.h>

void Output::initializeGL()
{
    Scene *scene { static_cast<Compositor*>(compositor())->scene.get() };
    m_target = scene->scene->makeTarget();
    m_target->setClearColor(0xFF202533);

    // Something it shows changed
    m_target->onMarkedDirty.subscribe(this, [this](AKTarget&) {
        if (!m_syncing)
            repaint();
    });

    repaint();
}

void Output::uninitializeGL()
{
    m_target.reset();
}

void Output::paintGL()
{
    Scene *scene { static_cast<Compositor*>(compositor())->scene.get() };

    CZCore::Get()->updateAnimations();

    // These changes are shown in this frame, there's no need for another one
    m_syncing = true;
    scene->sync();
    m_syncing = false;

    // Draw on the image the screen will show next, using the coordinates of the compositor
    m_target->surface = RSurface::WrapImage(image());
    m_target->surface->setGeometry({
        .viewport = SkRect::Make(rect()),
        .dst = SkRect::Make(image()->size()),
        .transform = transform()});
    m_target->setBakedNodesScale(scale());

    // Damage tracking: how old the image is, what the cursor covered, and what this frame changes
    m_target->age = imageAge();
    m_target->inDamage = &softwareCursorDamage();
    m_target->outDamage = &damage;

    scene->scene->render(m_target);
    updateSurfaces();

    if (CZCore::Get()->hasRunningAnimations())
        repaint();
}

void Output::availableGeometryChanged()
{
    LOutput::availableGeometryChanged();

    // Louvre doesn't know about the title bars
    for (LSurface *surface : compositor()->surfaces())
        if (surface->toplevel() && surface->toplevel()->isMaximized() && surface->toplevel()->exclusiveOutput() == this)
            static_cast<ToplevelRole*>(surface->toplevel())->moveToOutput(this);
}

void Output::updateSurfaces()
{
    for (LSurface *surface : compositor()->surfaces())
    {
        const SkIRect surfaceRect { SkIRect::MakePtSize(surface->rolePos(), surface->size()) };

        if (surface->cursorRole())
            surface->requestNextFrame();
        else if (surface->mapped())
        {
            // Tells the app which screens it's on, e.g. to use their scale
            for (LOutput *output : compositor()->outputs())
            {
                if (SkIRect::Intersects(output->rect(), surfaceRect))
                    surface->sendOutputEnterEvent(output);
                else
                    surface->sendOutputLeaveEvent(output);
            }

            // The app can draw its next frame
            if (SkIRect::Intersects(rect(), surfaceRect))
                surface->requestNextFrame();
        }
    }
}
