# 17. Sharing the Screen (LImageCaptureManager) {#tutorial_17_page}

Browsers, OBS Studio and video calls don't talk to your compositor to capture the screen. There are a few programs in between:

1. The app asks **xdg-desktop-portal**, over D-Bus.
2. It asks the portal made for your desktop. The one of Cuarzo is **xdg-desktop-portal-cz**, which is installed with the framework.
3. That one is a normal Wayland client: it captures a screen or a window of your compositor with the **ext-image-copy-capture**
   protocol, and sends the frames to the app through **PipeWire**.

Louvre handles the protocol, and copies only what changed on each frame. There are two things left for you: helping the portal find
your compositor, and asking the user.

## Finding the Compositor

D-Bus opens the portals, so they don't get the environment variables of your compositor. Send them in `main.cpp`, before
starting the process that launches apps:

**src/main.cpp**

```cpp
// Which portals to use, see cuarzo-portals.conf
setenv("XDG_CURRENT_DESKTOP", "Cuarzo", 1);

// D-Bus opens the portals: tell it too, along with the compositor they must connect to
if (system("dbus-update-activation-environment WAYLAND_DISPLAY=my-compositor XDG_CURRENT_DESKTOP=Cuarzo") != 0)
    puts("Apps won't be able to share the screen: there's no D-Bus session");
```

`cuarzo-portals.conf` is a file installed with the portal, which says which ones to use when the desktop is called Cuarzo.

> Always run your compositor with `dbus-run-session`, as in @ref tutorial_10_page. Otherwise you'd be changing the variables of your
> current desktop, and its apps would share the wrong screen.

## Asking the User

This already works, but by default Louvre accepts every request: any app could watch your screen without you knowing. Each one is an
CZ::LImageCaptureSession, which doesn't get any frame until you call @ref CZ::LImageCaptureSession::accept() "accept()". It doesn't
have to be right away, so there's time to ask:

**src/CaptureManager.h**

```cpp
#pragma once

#include <CZ/Louvre/Manager/LImageCaptureManager.h>

using namespace CZ;

class CaptureManager final : public LImageCaptureManager
{
public:
    using LImageCaptureManager::LImageCaptureManager;

    // An app wants to capture a screen or a window
    void sessionRequest(LImageCaptureSession *session) override;

    // It doesn't want to anymore
    void sessionDestroyed(LImageCaptureSession *session) override;
};
```

**src/CaptureManager.cpp**

```cpp
#include "CaptureManager.h"
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LImageCaptureSession.h>
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Roles/LSurface.h>

// The dock shows a small picture of each minimized window
static bool IsDock(LClient *client)
{
    for (LSurface *surface : compositor()->surfaces())
        if (surface->client() == client && surface->layerRole() && surface->layerRole()->scope() == "cz-shelf-dock")
            return true;

    return false;
}

void CaptureManager::sessionRequest(LImageCaptureSession *session)
{
    if (session->toplevel() && IsDock(session->client()))
        session->accept();
    else
        // The app waits until it's accepted or stopped. The next frame shows the dialog
        compositor()->repaintAllOutputs();
}

void CaptureManager::sessionDestroyed(LImageCaptureSession *)
{
    compositor()->repaintAllOutputs();
}
```

The dock is the exception: it captures the minimized windows to show a small picture of them, and it'd be annoying to be asked each time.

> Any app could say that it's the dock. That's enough for this tutorial, but in a real desktop also check which program it is, with
> CZ::LClient::credentials().

Add it to `createObjectRequest()`:

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LImageCaptureManager:
    return new CaptureManager(params);
```

## The Dialog

It's one more node of the scene, over everything else:

**src/CaptureDialog.h**

```cpp
#pragma once

#include <CZ/AK/AKTheme.h>
#include <CZ/AK/Effects/AKBackgroundBoxShadowEffect.h>
#include <CZ/AK/Nodes/AKButton.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKSolidColor.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/Louvre/Manager/LImageCaptureSession.h>

using namespace CZ;

// Asks the user whether an app can capture a screen or a window. It covers everything else
class CaptureDialog final : public AKSolidColor
{
public:
    CaptureDialog(AKNode *parent);

    // Shows the first request without an answer, if there's one
    void sync();

    // A click or a tap. Returns false if the dialog isn't open
    bool click(SkIPoint point);

private:
    void answer(bool allow);

    // The one it's asking about
    CZWeak<LImageCaptureSession> m_session;

    // Centered on the screen with the cursor
    AKContainer m_screen { YGFlexDirectionColumn, false, this };
    AKRoundSolidColor m_card { AKTheme::WindowBackground, 12, &m_screen };
    AKBackgroundBoxShadowEffect m_shadow { 32.f, {0, 12}, 0x60000000, false, &m_card };
    AKText m_title { "", &m_card };
    AKText m_text { "Only allow it if you have just asked an app to share or record it.", &m_card };
    AKContainer m_buttons { YGFlexDirectionRow, false, &m_card };
    AKButton m_deny { "Don't Allow", &m_buttons };
    AKButton m_allow { "Allow", &m_buttons };
};
```

**src/CaptureDialog.cpp**

```cpp
#include "CaptureDialog.h"
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LImageCaptureManager.h>
#include <CZ/Louvre/Roles/LToplevelRole.h>
#include <CZ/Louvre/Seat/LOutput.h>

CaptureDialog::CaptureDialog(AKNode *parent) : AKSolidColor(0x40000000, parent)
{
    // Over all the screens
    layout().setPositionType(YGPositionTypeAbsolute);
    layout().setWidthPercent(100.f);
    layout().setHeightPercent(100.f);
    setVisible(false);

    m_screen.layout().setPositionType(YGPositionTypeAbsolute);
    m_screen.layout().setJustifyContent(YGJustifyCenter);
    m_screen.layout().setAlignItems(YGAlignCenter);

    m_card.layout().setWidth(320.f);
    m_card.layout().setPadding(YGEdgeAll, 20.f);
    m_card.layout().setGap(YGGutterAll, 10.f);

    m_title.setFontSize(15.f);
    m_title.setFontStyle(SkFontStyle::Bold());
    m_text.setFontSize(12.f);
    m_text.setTextColor(AKTheme::SecondaryLabel);

    for (AKText *text : { &m_title, &m_text })
        text->setWraps(true);

    m_buttons.layout().setMargin(YGEdgeTop, 6.f);
    m_buttons.layout().setGap(YGGutterAll, 8.f);
    m_deny.setStyle(AKButton::Style::Secondary);

    for (AKButton *button : { &m_deny, &m_allow })
    {
        button->layout().setFlexGrow(1.f);
        button->layout().setFlexBasis(0.f);
        button->layout().setHeight(28.f);
    }
}

void CaptureDialog::sync()
{
    // Still waiting for the answer
    if (m_session && m_session->state() == LImageCaptureSession::Pending)
        return;

    m_session.reset();

    for (LImageCaptureSession *session : imageCaptureManager()->sessions())
    {
        if (session->state() == LImageCaptureSession::Pending)
        {
            m_session.reset(session);
            break;
        }
    }

    // Not the cursor of this node, but the one of the compositor
    LOutput *output { CZ::cursor()->output() };
    setVisible(m_session && output);

    if (!visible())
        return;

    if (LToplevelRole *window = m_session->toplevel())
        m_title.setText("An app wants to see the window “" + window->title() + "”");
    else
        m_title.setText("An app wants to see your screen");

    const SkIRect screen { output->rect() };
    m_screen.layout().setPosition(YGEdgeLeft, screen.x());
    m_screen.layout().setPosition(YGEdgeTop, screen.y());
    m_screen.layout().setWidth(screen.width());
    m_screen.layout().setHeight(screen.height());
}

bool CaptureDialog::click(SkIPoint point)
{
    if (!visible())
        return false;

    if (m_allow.worldRect().contains(point.x(), point.y()))
        answer(true);
    else if (m_deny.worldRect().contains(point.x(), point.y()))
        answer(false);

    return true;
}

void CaptureDialog::answer(bool allow)
{
    if (!m_session)
        return;

    LClient *client { m_session->client() };
    LToplevelRole *window { m_session->toplevel() };

    // An app that wants several screens makes a request for each one: ask only once
    const auto sessions { imageCaptureManager()->sessions() };

    for (LImageCaptureSession *session : sessions)
    {
        if (session->client() != client || session->toplevel() != window)
            continue;

        if (session->state() != LImageCaptureSession::Pending)
            continue;

        if (allow)
            session->accept();
        else
            session->stop();
    }

    compositor()->repaintAllOutputs();
}
```

- `sync()` is called on each frame, like the ones of the windows. It shows the first request that's still pending.
- It keeps that request in `m_session`, so the answer is always for the one the user was reading about. It's a CZ::CZWeak: it becomes null
  if the app gives up.
- It doesn't say which app it is, because the compositor only sees the portal.

Add it to `Scene.h`, after `lockScreen`:

**src/Scene.h**

```cpp
CaptureDialog captureDialog { &root };
```

And at the end of `Scene::sync()`:

**src/Scene.cpp**

```cpp
// The apps that want to capture the screen wait until it's unlocked
if (locked)
    captureDialog.setVisible(false);
else
    captureDialog.sync();
```

## Its Input

While it's open, nothing else gets the pointer. In `Seat::surfaceAt()`:

**src/Seat.cpp**

```cpp
LSurface *Seat::surfaceAt(SkIPoint point) const noexcept
{
    // The dialog covers everything
    if (static_cast<Compositor*>(compositor())->scene->captureDialog.visible())
        return nullptr;

    // A title bar covers what's behind it
    return Decoration::At(point) ? nullptr : LSeat::surfaceAt(point);
}
```

In `Pointer::grabWindow()`, before looking for a title bar:

**src/Pointer.cpp**

```cpp
// While the dialog is open, only it gets clicks
if (static_cast<Compositor*>(compositor())->scene->captureDialog.click(pos))
{
    m_button = event.button;
    return true;
}
```

And at the beginning of `Touch::touchDownEvent()`, where `point` is now calculated first:

**src/Touch.cpp**

```cpp
void Touch::touchDownEvent(const CZTouchDownEvent &event)
{
    m_fingers[event.id] = event.pos.y();

    if (m_swiping)
        return;

    const SkPoint pos { toGlobal(outputFor(event.device.get()), event.pos) };
    const SkIPoint point(pos.x(), pos.y());

    if (static_cast<Compositor*>(compositor())->scene->captureDialog.click(point))
        return;

    if (m_fingers.size() < 3)
```

These files need new headers:

| File | Include |
|---|---|
| `Scene.h` | `"CaptureDialog.h"` |
| `Compositor.cpp` | `"CaptureManager.h"` |
| `Touch.cpp` | `"Compositor.h"` |
| `main.cpp` | `<cstdio>` |

Add `src/CaptureDialog.cpp` and `src/CaptureManager.cpp` to `meson.build`.

## Try It

Open OBS Studio and add a **Screen Capture (PipeWire)** source:

![The dialog asks before sharing a window](https://i.imgur.com/DDhl1hX.jpg)

After allowing it, OBS shows the window:

![OBS Studio capturing Levels Pro](https://i.imgur.com/vWtFJhl.jpg)

With a single screen, the portal shares it right away. To choose between several, or a window, it opens a menu like `wofi` or
`fuzzel`, so install one of them.

Screenshot tools like `grim` use the same protocol, so they ask too.

And that's it. You have a desktop with a top bar, global menus, a dock, icons, title bars, blur, animations and screen sharing:

![The finished compositor](https://i.imgur.com/0UWlaVu.jpg)

If something doesn't match, compare it with the [finished project](https://github.com/CuarzoSoftware/Louvre/tree/main/doxygen/tutorial-code).

Next: @ref tutorial_18_page
