# 13. A Scene with Kay {#tutorial_13_page}

With @ref module_kay "Kay" you don't draw: you describe what's on the screen with a tree of **nodes**, and
it draws only the parts that changed. It also skips what's covered by something else.

You need three things:

- `Scene`: the tree, shared by all the screens.
- `SurfaceView`: the nodes of a surface.
- `Output`: shows the part of the scene where each screen is.

Before each frame, the state of the surfaces is copied to their nodes. Kay compares it with the previous one,
and finds out by itself what to draw.

**meson.build**

```meson
dependencies = [
    dependency('cz-louvre'),
    dependency('cz-heaven-compositor'),
    dependency('cz-kay'),
    dependency('libinput')]
```

## The Scene

**src/Scene.h**

```cpp
#pragma once

#include <CZ/AK/AKApp.h>
#include <CZ/AK/AKScene.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <vector>

using namespace CZ;

class Scene
{
public:
    Scene();

    // Updates the nodes with the state of the surfaces
    void sync();

    // Replaces the children of a node, unless they're already those
    static void SetChildren(AKNode &node, const std::vector<AKNode*> &children);

    std::shared_ptr<AKApp> app { AKApp::GetOrMake() };
    std::shared_ptr<AKScene> scene { AKScene::Make() };
    AKContainer root;

    // From the bottom to the top
    AKContainer desktop { YGFlexDirectionColumn, false, &root };
    AKContainer dragIcon { YGFlexDirectionColumn, false, &root };
    AKContainer lockScreen { YGFlexDirectionColumn, false, &root };
};
```

**src/Scene.cpp**

```cpp
#include "Scene.h"
#include "Surface.h"
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>

Scene::Scene()
{
    scene->setRoot(&root);
}

void Scene::sync()
{
    std::vector<AKNode*> windows, icons, locks;

    // From the background to the overlay, and from the bottom to the top
    for (const auto &layer : compositor()->layers())
    {
        for (LSurface *surface : layer)
        {
            // The ones with a parent go inside its view, and Louvre draws the cursor
            if (surface->parent() || surface->cursorRole())
                continue;

            AKNode *view { &static_cast<Surface*>(surface)->view };

            if (surface->dndIcon())
                icons.push_back(view);
            else if (surface->sessionLock())
                locks.push_back(view);
            else
                windows.push_back(view);
        }
    }

    SetChildren(desktop, windows);
    SetChildren(dragIcon, icons);
    SetChildren(lockScreen, locks);

    for (LSurface *surface : compositor()->surfaces())
        static_cast<Surface*>(surface)->view.sync();

    // Locked: show nothing but the lock screen
    const bool locked { sessionLockManager()->state() != LSessionLockManager::Unlocked };
    desktop.setVisible(!locked);
    dragIcon.setVisible(!locked);
    lockScreen.setVisible(locked);
}

void Scene::SetChildren(AKNode &node, const std::vector<AKNode*> &children)
{
    if (node.children() == children)
        return;

    while (!node.children().empty())
        node.children().back()->setParent(nullptr);

    for (AKNode *child : children)
        child->setParent(&node);
}
```

## The Nodes of a Surface

A CZ::AKContainer groups other nodes, and a CZ::AKImage shows an image. The order of the children is the order
in which they're drawn.

**src/SurfaceView.h**

```cpp
#pragma once

#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKImage.h>

using namespace CZ;

class Surface;

// The nodes of a surface, and of everything that belongs to it
class SurfaceView final : public AKContainer
{
public:
    SurfaceView(Surface &surface);

    // Copies the state of the surface
    void sync();

    Surface &surface;

    // From the bottom to the top
    AKContainer below { YGFlexDirectionColumn, false, this };    // Subsurfaces
    AKImage image { this };
    AKContainer above { YGFlexDirectionColumn, false, this };    // Subsurfaces
    AKContainer children { YGFlexDirectionColumn, false, this }; // Menus and dialogs
};
```

**src/SurfaceView.cpp**

```cpp
#include "Compositor.h"
#include "Surface.h"
#include "SurfaceView.h"
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Roles/LPopupRole.h>
#include <CZ/Louvre/Roles/LSubsurfaceRole.h>
#include <CZ/Louvre/Roles/LToplevelRole.h>

SurfaceView::SurfaceView(Surface &surface) : surface(surface)
{
    // Always at the position Louvre gives it, whatever its parent node is
    layout().setAnchorNode(&static_cast<Compositor*>(compositor())->scene->root);

    for (AKContainer *container : { &below, &above, &children })
        container->layout().setPositionType(YGPositionTypeAbsolute);

    image.layout().setWidthPercent(100.f);
    image.layout().setHeightPercent(100.f);
    image.setSrcRectMode(AKImage::SrcRectMode::Custom);

    // The apps tell what changed, see Surface::damageChanged()
    image.enableAutoDamage(false);
}

void SurfaceView::sync()
{
    LToplevelRole *window { surface.toplevel() };
    setVisible(surface.mapped() && !(window && window->isMinimized()));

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
```

The position and the size are set in the @ref CZ::AKLayout "layout" of the node, which works like CSS
flexbox. Normally the position is relative to the parent node, but Louvre gives global ones: that's why the
views are anchored to the root.

Each surface has its view, and tells it which part of the image changed (the **damage**):

**src/Surface.h**

```cpp
void mappingChanged() override;
void appMenuChanged() override;
void damageChanged() override;

// The nodes that show it
SurfaceView view { *this };
```

Include `SurfaceView.h` in that header.

**src/Surface.cpp**

```cpp
void Surface::damageChanged()
{
    // Only what the app changed is drawn again
    view.image.addDamage(damage());
    LSurface::damageChanged();
}
```

## The Screens

A CZ::AKTarget is where a scene is drawn. This replaces everything from the previous chapter:

**src/Output.h**

```cpp
#pragma once

#include <CZ/AK/AKTarget.h>
#include <CZ/Louvre/Seat/LOutput.h>

using namespace CZ;

class Output final : public LOutput
{
public:
    using LOutput::LOutput;

    void initializeGL() override;
    void paintGL() override;
    void uninitializeGL() override;

private:
    void updateSurfaces();

    // The part of the scene shown by this screen
    std::shared_ptr<AKTarget> m_target;
    bool m_syncing { false };
};
```

**src/Output.cpp**

```cpp
#include "Compositor.h"
#include "Output.h"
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
```

Screens have two or three images, and use a different one for each frame.
@ref CZ::LOutput::imageAge() "imageAge()" tells how many frames ago this one was drawn, so Kay knows
which changes it's missing.

The scene must exist before the screens are turned on. Declare it in `Compositor.h`, which has to include
`Scene.h` and `<memory>`:

**src/Compositor.h**

```cpp
// What the screens show
std::unique_ptr<Scene> scene;
```

**src/Compositor.cpp**

```cpp
void Compositor::initialized() noexcept
{
    // Before the screens are turned on, since they draw it
    scene = std::make_unique<Scene>();

    // Loads the cursors, and turns on the screens, one next to the other
    LCompositor::initialized();

    initMenus();

    // The desktop, the top bar and the dock are apps
    LLauncher::launch("cz-desk");
    LLauncher::launch("cz-firmament");
    LLauncher::launch("cz-shelf");
}
```

It looks as before, except for the border. But now, when the cursor of the terminal blinks, only the cursor is drawn.

Next: @ref tutorial_14_page
