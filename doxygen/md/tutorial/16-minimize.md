# 16. Minimizing into the Dock {#tutorial_16_page}

When a window is minimized it just disappears, and it's not clear where it went. In this chapter it flies to its place in
the dock, and comes back from there.

Animating the window itself would be difficult: the app would have to resize it on each frame. Instead, take a
**picture** of it, hide the window, and animate the picture.

**src/MinimizeAnimation.h**

```cpp
#pragma once

#include <CZ/AK/Nodes/AKImage.h>
#include <CZ/Core/CZLinearAnimation.h>

using namespace CZ;

class ToplevelRole;

// A picture of a window that shrinks into the dock, or grows from it
class MinimizeAnimation
{
public:
    MinimizeAnimation(ToplevelRole &window);

    // The window was minimized or restored
    void start();

    // Takes the picture, if start() needs one. Before a frame is drawn
    void prepare();

    bool running() const noexcept { return m_animation.isRunning(); }

private:
    // Where the dock shows the window
    SkRect dockRect() const;
    void update(float progress);

    ToplevelRole &m_window;
    AKImage m_picture;
    SkRect m_rect;
    bool m_pending { false };
    CZLinearAnimation m_animation;
};
```

**src/MinimizeAnimation.cpp**

```cpp
#include "Compositor.h"
#include "MinimizeAnimation.h"
#include "Surface.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZEase.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/Roles/LForeignToplevelController.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Ream/RSurface.h>

// Room for the title bar and the shadow
static constexpr int Margin { 64 };

static Scene &GetScene()
{
    return *static_cast<Compositor*>(compositor())->scene;
}

MinimizeAnimation::MinimizeAnimation(ToplevelRole &window) : m_window(window)
{
    m_picture.layout().setPositionType(YGPositionTypeAbsolute);
    m_picture.setPassive();
    m_picture.setVisible(false);
    m_picture.setParent(&GetScene().animations);

    m_animation.setDuration(350);
    m_animation.onUpdate.subscribe(&m_picture, [this](CZAnimation *animation) {
        update(animation->value());
    });
    m_animation.onFinish.subscribe(&m_picture, [this](CZAnimation*) {
        m_picture.setVisible(false);
        compositor()->repaintAllOutputs();
    });
}

void MinimizeAnimation::start()
{
    // To restore it, the picture taken when it was minimized is still there
    if (m_window.isMinimized())
        m_pending = true;
    else if (m_picture.image())
        m_animation.reset();

    compositor()->repaintAllOutputs();
}

void MinimizeAnimation::prepare()
{
    if (!m_pending)
        return;

    m_pending = false;

    auto &view { static_cast<Surface*>(m_window.surface())->view };
    const SkIRect rect { SkIRect::MakePtSize(m_window.rolePos(), m_window.surface()->size()).makeOutset(Margin, Margin) };
    const float scale { cursor()->output()->scale() };

    // Another scene with only the window, without its menus and dialogs. Scene::sync() puts it back
    AKContainer root;
    root.layout().setWidth(rect.right());
    root.layout().setHeight(rect.bottom());
    view.children.setVisible(false);
    view.layout().setAnchorNode(&root);
    view.setParent(&root);

    auto scene { AKScene::Make() };
    scene->setRoot(&root);

    auto target { scene->makeTarget() };
    target->surface = RSurface::Make(rect.size(), scale, true);
    target->surface->setGeometry({
        .viewport = SkRect::Make(rect),
        .dst = SkRect::Make(target->surface->image()->size()),
        .transform = CZTransform::Normal});
    target->setBakedNodesScale(scale);
    scene->render(target);

    view.setParent(nullptr);
    view.layout().setAnchorNode(&GetScene().root);
    view.children.setVisible(true);

    m_picture.setImage(target->surface->image());
    m_rect = SkRect::Make(rect);
    m_animation.reset();
}

SkRect MinimizeAnimation::dockRect() const
{
    // The dock is a client that controls the windows of the others
    for (LForeignToplevelController *controller : m_window.foreignControllers())
        if (controller->taskbar() && !controller->taskbarIconRect().isEmpty())
            return SkRect::Make(controller->taskbarIconRect().makeOffset(controller->taskbar()->rolePos()));

    // Without a dock, the bottom of the screen
    const SkRect screen { SkRect::Make(cursor()->output()->rect()) };
    return SkRect::MakeXYWH(screen.centerX(), screen.bottom(), 1.f, 1.f);
}

void MinimizeAnimation::update(float progress)
{
    // 0 is the window, and 1 the dock
    const float t(CZEase::InOutCubic(m_window.isMinimized() ? progress : 1.f - progress));
    const SkRect dock { dockRect() };
    const auto mix = [t](float from, float to) { return from + (to - from) * t; };

    m_picture.layout().setPosition(YGEdgeLeft, mix(m_rect.x(), dock.x()));
    m_picture.layout().setPosition(YGEdgeTop, mix(m_rect.y(), dock.y()));
    m_picture.layout().setWidth(mix(m_rect.width(), dock.width()));
    m_picture.layout().setHeight(mix(m_rect.height(), dock.height()));
    m_picture.setOpacity(1.f - t * t);
    m_picture.setVisible(true);
}
```

- **The picture.** Kay can draw a scene anywhere, not only on a screen. `prepare()` puts the nodes of the window alone in another
  scene, and draws it into a new image (CZ::RSurface). It has the title bar, the shadow and the subsurfaces.
- **The place.** Docks tell where they show each window through a CZ::LForeignToplevelController. It's read on each
  frame, because the dock is moving too: it's making room for the window.
- **Restoring.** It's the same animation, backwards.

Each window has one. In `ToplevelRole.h`, include `MinimizeAnimation.h` and add:

**src/ToplevelRole.h**

```cpp
void minimizedChanged() override;

MinimizeAnimation minimizeAnimation { *this };
```

**src/ToplevelRole.cpp**

```cpp
void ToplevelRole::minimizedChanged()
{
    // Takes the keyboard from it
    LToplevelRole::minimizedChanged();
    minimizeAnimation.start();
}
```

The pictures go above the windows. Add a container to `Scene.h`, after `desktop`:

**src/Scene.h**

```cpp
AKContainer animations { YGFlexDirectionColumn, false, &root };
```

And use it in `Scene.cpp`, first in the constructor:

**src/Scene.cpp**

```cpp
for (AKContainer *node : { &desktop, &animations, &dragIcon, &lockScreen })
    node->setPassive();
```

Then at the beginning of `sync()`, before the window is hidden:

**src/Scene.cpp**

```cpp
void Scene::sync()
{
    for (LSurface *surface : compositor()->surfaces())
        if (surface->toplevel())
            static_cast<ToplevelRole*>(surface->toplevel())->minimizeAnimation.prepare();
```

And at its end, so they aren't shown over the lock screen:

**src/Scene.cpp**

```cpp
desktop.setVisible(!locked);
animations.setVisible(!locked);
```

Last, the window stays hidden until the animation ends. In `SurfaceView::sync()`:

**src/SurfaceView.cpp**

```cpp
setVisible(surface.mapped() && !(window && (window->isMinimized() || window->minimizeAnimation.running())));
```

Add `src/MinimizeAnimation.cpp` to `meson.build`, and press the yellow button, or **Alt + H**. To bring the window back,
click it in the dock.

![Levels Pro on its way to the dock](https://i.imgur.com/2S6uiOB.jpg)

If something doesn't match, compare it with the [finished project](https://github.com/CuarzoSoftware/Louvre/tree/main/doxygen/tutorial-code).

Next: @ref tutorial_17_page
