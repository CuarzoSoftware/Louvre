# 14. Title Bars, Shadows and Animations {#tutorial_14_page}

Some apps draw their own title bar, like GTK ones. Others, like foot, let the compositor do it, which
is called **server-side decorations**. Now that there's a scene, it's only a matter of adding more nodes.

## The Decoration

**src/Decoration.h**

```cpp
#pragma once

#include <CZ/AK/Effects/AKBackgroundBoxShadowEffect.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/AK/Nodes/AKWindowButton.h>
#include <CZ/Core/CZDoubleClick.h>

using namespace CZ;

class Surface;
class ToplevelRole;

// Title bar and shadow of a window
class Decoration final : public AKContainer
{
public:
    static constexpr int TitleBarHeight { 28 };

    Decoration(Surface &surface, AKNode *parent);

    // The title bar at the given point, or null
    static Decoration *At(SkIPoint point);

    // Copies the state of the window
    void sync();

    // A press on the title bar. Returns true if it should move the window
    bool press(SkIPoint point);
    void release(SkIPoint point);

    // It may be null while the window is being closed
    ToplevelRole *window() const;

    bool hovered { false };

private:
    AKWindowButton *buttonAt(SkIPoint point);

    Surface &m_surface;
    AKBackgroundBoxShadowEffect m_shadow { 24.f, {0, 10}, 0x80000000, false, this };
    AKRoundSolidColor m_bar { SK_ColorWHITE, 0, this };
    AKText m_title { "", &m_bar };
    AKWindowButton m_close { AKWindowButton::Close, &m_bar };
    AKWindowButton m_minimize { AKWindowButton::Minimize, &m_bar };
    AKWindowButton m_maximize { AKWindowButton::Maximize, &m_bar };
    AKWindowButton *m_pressed { nullptr };
    CZDoubleClick m_doubleClick;
};
```

**src/Decoration.cpp**

```cpp
#include "Compositor.h"
#include "Decoration.h"
#include "Surface.h"
#include "ToplevelRole.h"

Decoration::Decoration(Surface &surface, AKNode *parent) : AKContainer(YGFlexDirectionColumn, false, parent), m_surface(surface)
{
    // Around the content of the window: the title bar is above it, and the shadow surrounds both
    layout().setPositionType(YGPositionTypeAbsolute);
    layout().setPosition(YGEdgeTop, -TitleBarHeight);
    layout().setPosition(YGEdgeBottom, 0.f);
    layout().setWidthPercent(100.f);

    m_bar.layout().setHeight(TitleBarHeight);
    m_bar.layout().setJustifyContent(YGJustifyCenter);
    m_bar.layout().setAlignItems(YGAlignCenter);

    // Only the title bar and its buttons get input
    setPassive();
    m_title.setPassive();

    int x { 10 };

    for (AKWindowButton *button : { &m_close, &m_minimize, &m_maximize })
    {
        button->layout().setPositionType(YGPositionTypeAbsolute);
        button->layout().setPosition(YGEdgeLeft, x);
        button->layout().setPosition(YGEdgeTop, 8.f);
        x += 20;
    }
}

Decoration *Decoration::At(SkIPoint point)
{
    // The topmost node there: it's part of a decoration if one of its parents is one
    AKNode *node { static_cast<Compositor*>(compositor())->scene->scene->nodeAt(SkPoint::Make(point.x(), point.y())) };

    for (; node; node = node->parent())
        if (auto *decoration = dynamic_cast<Decoration*>(node))
            return decoration->window() ? decoration : nullptr;

    return nullptr;
}

ToplevelRole *Decoration::window() const
{
    return static_cast<ToplevelRole*>(m_surface.toplevel());
}

void Decoration::sync()
{
    const bool active { window()->isActivated() };
    const int corner { window()->isMaximized() ? 0 : 10 };
    const CZBorderRadius radius(corner, corner, 0, 0);

    m_title.setText(window()->title());
    m_title.setTextColor(active ? 0xFF303030 : 0xFFA0A0A0);
    m_bar.setBackgroundColor(active ? 0xFFE8E8E8 : 0xFFF6F6F6);
    m_bar.setBorderRadius(radius);
    m_shadow.setBorderRadius(radius);
    m_shadow.setOpacity(active ? 1.f : 0.5f);
    m_shadow.setVisible(!window()->isMaximized());

    for (AKWindowButton *button : { &m_close, &m_minimize, &m_maximize })
    {
        if (button == m_pressed)
            button->setState(AKWindowButton::Pressed);
        else if (hovered)
            button->setState(AKWindowButton::Hover);
        else
            button->setState(active ? AKWindowButton::Normal : AKWindowButton::Disabled);
    }
}

bool Decoration::press(SkIPoint point)
{
    m_pressed = buttonAt(point);

    if (m_pressed)
        return false;

    if (m_doubleClick.press())
    {
        window()->setMaximized(!window()->isMaximized());
        return false;
    }

    return true;
}

void Decoration::release(SkIPoint point)
{
    AKWindowButton *button { m_pressed };
    m_pressed = nullptr;

    // Released somewhere else: the user changed their mind
    if (!button || button != buttonAt(point))
        return;

    if (button == &m_close)
        window()->close();
    else if (button == &m_minimize)
        window()->setMinimized(true);
    else
        window()->setMaximized(!window()->isMaximized());
}

AKWindowButton *Decoration::buttonAt(SkIPoint point)
{
    for (AKWindowButton *button : { &m_close, &m_minimize, &m_maximize })
        if (button->worldRect().contains(point.x(), point.y()))
            return button;

    return nullptr;
}
```

Kay already has the buttons (CZ::AKWindowButton), the text (CZ::AKText) and the shadow
(CZ::AKBackgroundBoxShadowEffect). To know what's under the pointer,
@ref CZ::AKScene::nodeAt() "nodeAt()" returns the topmost node at a point. Nodes that shouldn't get
input are made *passive*.

## Adding It to the View

In `SurfaceView.h`, below everything else, along with an animation:

**src/SurfaceView.h**

```cpp
// Makes it appear little by little
void fadeIn();
```

**src/SurfaceView.h**

```cpp
    // From the bottom to the top
    AKContainer frame { YGFlexDirectionColumn, false, this };    // Title bar and shadow
    AKContainer below { YGFlexDirectionColumn, false, this };    // Subsurfaces
    AKImage image { this };
    AKContainer above { YGFlexDirectionColumn, false, this };    // Subsurfaces
    AKContainer children { YGFlexDirectionColumn, false, this }; // Menus and dialogs

private:
    std::unique_ptr<Decoration> m_decoration;
    CZLinearAnimation m_fade;
```

In `SurfaceView.cpp`, the constructor and `fadeIn()` become:

**src/SurfaceView.cpp**

```cpp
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
```

In `sync()`, get the window as one of yours:

**src/SurfaceView.cpp**

```cpp
auto *window { static_cast<ToplevelRole*>(surface.toplevel()) };
```

And after setting the opaque region:

**src/SurfaceView.cpp**

```cpp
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
```

The windows appear little by little when they're mapped. At the end of `Surface::mappingChanged()`:

**src/Surface.cpp**

```cpp
window->activate();
view.fadeIn();
```

## Making Room for It

The position of the window is now the one of its title bar, and the content goes below. Add this to
`ToplevelRole`:

**src/ToplevelRole.h**

```cpp
// 0 if the app draws its own title bar, or in fullscreen
int titleBarHeight() const;

// Below the title bar
SkIPoint rolePos() const override;
```

**src/ToplevelRole.h**

```cpp
// What the apps ask for
void configureRequest() override;
```

**src/ToplevelRole.cpp**

```cpp
int ToplevelRole::titleBarHeight() const
{
    return decorationMode() == ServerSide && !isFullscreen() ? Decoration::TitleBarHeight : 0;
}

SkIPoint ToplevelRole::rolePos() const
{
    return LToplevelRole::rolePos() + SkIPoint(0, titleBarHeight());
}

void ToplevelRole::configureRequest()
{
    LToplevelRole::configureRequest();

    // Ignored by the apps that can only draw their own title bar
    configureDecorationMode(ServerSide);
}
```

@ref CZ::LToplevelRole::configureRequest() "configureRequest()" is called once per window, before it's shown for
the first time. It's where to say how it should start.

Maximized windows have to leave room for it. In `targetRect()`:

**src/ToplevelRole.cpp**

```cpp
if (output && state.has(CZWinMaximized))
{
    SkIRect rect { output->availableGeometry().makeOffset(output->pos()) };

    if (pendingConfiguration().decorationMode == ServerSide)
        rect.fBottom -= Decoration::TitleBarHeight;

    return rect;
}
```

And the title bar is part of the window. In `At()`:

**src/ToplevelRole.cpp**

```cpp
ToplevelRole *ToplevelRole::At(SkIPoint point)
{
    if (auto *decoration = Decoration::At(point))
        return decoration->window();

    LSurface *surface { seat()->surfaceAt(point) };
```

## Input

Louvre doesn't know about the title bars, so it'd send the events to the window behind. Override
@ref CZ::LSeat::surfaceAt() "surfaceAt()" in `Seat`:

**src/Seat.h**

```cpp
// The surface that gets the input at the given point
LSurface *surfaceAt(SkIPoint point) const noexcept override;
```

**src/Seat.cpp**

```cpp
LSurface *Seat::surfaceAt(SkIPoint point) const noexcept
{
    // A title bar covers what's behind it
    return Decoration::At(point) ? nullptr : LSeat::surfaceAt(point);
}
```

The pointer drags the title bar, and presses its buttons:

**src/Pointer.h**

```cpp
// Window being moved or resized, and the button that does it
CZWeak<ToplevelRole> m_window;

// Title bars under the pointer, and with a button pressed
CZWeak<Decoration> m_hovered, m_pressed;
UInt32 m_button { 0 };
```

**src/Pointer.cpp**

```cpp
void Pointer::pointerButtonEvent(const CZPointerButtonEvent &event)
{
    if (event.pressed && grabWindow(event))
        return;

    if (!event.pressed && event.button == m_button)
    {
        m_button = 0;

        if (m_pressed)
        {
            m_pressed->release(CursorPos());
            m_pressed.reset();
            compositor()->repaintAllOutputs();
        }

        if (m_window)
        {
            m_window->moveSession().stop();
            m_window->resizeSession().stop();
            m_window.reset();
        }

        return;
    }

    LPointer::pointerButtonEvent(event);

    // On the desktop: no window is the active one
    if (LToplevelRole *active = seat()->activeToplevel(); active && event.pressed && Compositor::IsDesktop(focus()))
        active->configureState(active->pendingConfiguration().windowState & ~CZWinActivated);
}

bool Pointer::grabWindow(const CZPointerButtonEvent &event)
{
    if (m_button || sessionLockManager()->state() != LSessionLockManager::Unlocked)
        return false;

    const SkIPoint pos { CursorPos() };

    // On its title bar
    if (auto *decoration = Decoration::At(pos); decoration && event.button == BTN_LEFT)
    {
        seat()->dismissPopups();
        decoration->window()->activate();

        if (decoration->press(pos))
            decoration->window()->moveSession().start(event, pos);

        m_pressed.reset(decoration);
        m_window.reset(decoration->window());
        m_button = event.button;
        return true;
    }

    // Or anywhere, with Alt
    if (!seat()->keyboard()->isKeyCodePressed(KEY_LEFTALT))
        return false;

    auto *window { ToplevelRole::At(pos) };

    if (!window || window->isFullscreen())
        return false;

    if (event.button == BTN_LEFT)
        window->moveSession().start(event, pos);
    else if (event.button == BTN_RIGHT && !window->fillsScreen())
    {
        // The corner closest to the pointer
        const SkIPoint local { pos - window->surface()->pos() };
        CZBitset<CZEdge> edges;
        edges.add(local.x() < window->windowGeometry().width() / 2 ? CZEdgeLeft : CZEdgeRight);
        edges.add(local.y() < window->windowGeometry().height() / 2 ? CZEdgeTop : CZEdgeBottom);
        window->resizeSession().start(event, edges, pos);
    }
    else
        return false;

    window->activate();
    m_window.reset(window);
    m_button = event.button;
    return true;
}

void Pointer::pointerMoveEvent(const CZPointerMoveEvent &event)
{
    // A copy, since restoreDragged() changes the list
    const auto sessions { seat()->toplevelMoveSessions() };

    for (LToplevelMoveSession *session : sessions)
        if (!session->triggeringEvent().isTouchEvent())
            static_cast<ToplevelRole*>(session->toplevel())->restoreDragged(CursorPos());

    LPointer::pointerMoveEvent(event);

    // The buttons show their symbols with the pointer over the title bar
    if (auto *decoration = Decoration::At(CursorPos()); decoration != m_hovered)
    {
        if (m_hovered)
            m_hovered->hovered = false;

        if (decoration)
            decoration->hovered = true;

        m_hovered.reset(decoration);
        compositor()->repaintAllOutputs();
    }
}
```

And the fingers too. In `Touch::touchDownEvent()`:

**src/Touch.cpp**

```cpp
if (m_fingers.size() < 3)
{
    LTouch::touchDownEvent(event);

    const SkPoint pos { toGlobal(outputFor(event.device.get()), event.pos) };
    const SkIPoint point(pos.x(), pos.y());

    if (auto *decoration = Decoration::At(point))
    {
        decoration->window()->activate();

        if (decoration->press(point))
            decoration->window()->moveSession().start(event, point);
        else
            decoration->release(point);
    }

    return;
}
```

Kay needs to know where there may be input. In `Scene.cpp`, the constructor becomes:

**src/Scene.cpp**

```cpp
Scene::Scene()
{
    scene->setRoot(&root);

    // They only hold other nodes: the input goes through them
    for (AKContainer *node : { &desktop, &dragIcon, &lockScreen })
        node->setPassive();

    // The animations advance with each frame, see Output::paintGL()
    CZCore::Get()->setAnimationInterval(0);
}
```

And before checking whether it's locked, in `sync()`:

**src/Scene.cpp**

```cpp
// As big as all the screens together: outside of it there's no input
SkIRect screens { SkIRect::MakeEmpty() };

for (LOutput *output : compositor()->outputs())
    screens.join(output->rect());

root.layout().setWidth(screens.right());
root.layout().setHeight(screens.bottom());
```

## Running the Animations

They advance once per frame, and while there's one running each frame asks for the next. In `Output.cpp`:

**src/Output.cpp**

```cpp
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
```

`availableGeometryChanged()` is called when a panel appears or disappears. Declare it in `Output.h`:

**src/Output.h**

```cpp
void uninitializeGL() override;
void availableGeometryChanged() override;
```

Double click a title bar to maximize the window, or drag it to restore it:

![A terminal with the new title bar](https://i.imgur.com/nIFMg2z.jpg)

These files need new headers:

| File | Include |
|---|---|
| `SurfaceView.h` | `"Decoration.h"`, `<CZ/Core/CZLinearAnimation.h>`, `<memory>` |
| `SurfaceView.cpp` | `"ToplevelRole.h"` |
| `ToplevelRole.cpp`, `Seat.cpp`, `Touch.cpp`, `Pointer.h` | `"Decoration.h"` |
| `Output.cpp` | `"ToplevelRole.h"`, `<CZ/Core/CZCore.h>` |
| `Scene.cpp` | `<CZ/Core/CZCore.h>`, `<CZ/Louvre/Seat/LOutput.h>` |

If something doesn't match, compare it with the [finished project](https://github.com/CuarzoSoftware/Louvre/tree/main/doxygen/tutorial-code).

Next: @ref tutorial_15_page
