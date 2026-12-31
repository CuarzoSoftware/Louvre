#include "Compositor.h"
#include "Surface.h"
#include "SurfaceView.h"
#include "ToplevelRole.h"
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Roles/LPopupRole.h>
#include <CZ/Louvre/Roles/LSubsurfaceRole.h>

SurfaceView::SurfaceView(Surface &surface) : surface(surface)
{
    // Always at the position Louvre gives it, whatever its parent node is
    layout().setAnchorNode(&static_cast<Compositor*>(compositor())->scene->root);

    for (AKContainer *container : { &frame, &below, &above, &children })
    {
        container->layout().setPositionType(YGPositionTypeAbsolute);
        container->setPassive();
    }

    // As big as the surface: the decoration goes around it
    frame.layout().setWidthPercent(100.f);
    frame.layout().setHeightPercent(100.f);
    setPassive();

    image.layout().setWidthPercent(100.f);
    image.layout().setHeightPercent(100.f);
    image.setSrcRectMode(AKImage::SrcRectMode::Custom);

    // The apps tell what changed, see Surface::damageChanged()
    image.enableAutoDamage(false);

    m_fade.setDuration(200);
    m_fade.onUpdate.subscribe(this, [this](CZAnimation *animation) {
        setTreeOpacity(animation->value());
    });
    m_fade.onFinish.subscribe(this, [this](CZAnimation*) {
        setTreeOpacity(1.f);
    });
}

void SurfaceView::fadeIn()
{
    m_fade.start();
}

void SurfaceView::sync()
{
    auto *window { static_cast<ToplevelRole*>(surface.toplevel()) };
    setVisible(surface.mapped() && !(window && (window->isMinimized() || window->minimizeAnimation.running())));

    if (!visible())
        return;

    const SkIPoint pos { surface.rolePos() };
    layout().setPosition(YGEdgeLeft, pos.x());
    layout().setPosition(YGEdgeTop, pos.y());
    layout().setWidth(surface.size().width());
    layout().setHeight(surface.size().height());

    image.setImage(surface.image());
    image.setCustomSrcRect(surface.srcRect());
    image.setCustomSrcRectScale(surface.scale());
    image.setSrcTransform(surface.bufferTransform());

    // What's behind it isn't drawn
    image.opaqueRegion.set(surface.opaqueRegion());

    // Where it gets input
    image.setInputRegion(&surface.inputRegion());

    if (window && window->titleBarHeight() > 0)
    {
        if (!m_decoration)
            m_decoration = std::make_unique<Decoration>(surface, &frame);

        m_decoration->sync();
    }
    else
        m_decoration.reset();

    std::vector<AKNode*> nodes;
    const auto add = [&nodes](const auto &roles) {
        for (auto *role : roles)
            nodes.push_back(&static_cast<Surface*>(role->surface())->view);
    };

    add(surface.subsurfacesBelow());
    Scene::SetChildren(below, nodes);
    nodes.clear();

    add(surface.subsurfacesAbove());
    Scene::SetChildren(above, nodes);
    nodes.clear();

    if (window)
    {
        add(window->childPopups());
        add(window->childToplevels());
    }
    else if (surface.popup())
        add(surface.popup()->childPopups());
    else if (surface.layerRole())
        add(surface.layerRole()->childPopups());

    Scene::SetChildren(children, nodes);
}
