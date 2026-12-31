# 11. The Global Menu (LClient) {#tutorial_11_page}

The top bar has the menus of the active app: File, Edit... But so far it always shows the desktop's, since it can't know
which window is active. Only the compositor knows.

@ref module_heaven "Heaven" connects the three parts, through D-Bus:

- The **apps** publish their menus.
- The **bar** shows the ones of the active app.
- The **compositor** says which app that is.

Add its library:

**meson.build**

```meson
dependencies = [
    dependency('cz-louvre'),
    dependency('cz-heaven-compositor'),
    dependency('libinput')]
```

## Who Is Who

A CZ::LClient is a connection of an app to the compositor. D-Bus has its own names for the apps, so when one
publishes its menus, Heaven tells the compositor which client it belongs to. Save that name in a class of your own:

**src/Client.h**

```cpp
#pragma once

#include <CZ/Louvre/LClient.h>
#include <string>

using namespace CZ;

class Client final : public LClient
{
public:
    using LClient::LClient;

    // Its name on D-Bus, once it has told Heaven that it has menus
    std::string dbusId;
};
```

## The Active App

Declare these in `Compositor.h`:

**src/Compositor.h**

```cpp
#include <CZ/Heaven/Compositor/HNCompositor.h>
#include <CZ/Louvre/LCompositor.h>
#include <memory>

using namespace CZ;
using namespace CZ::HNCompositorAPI;
```

**src/Compositor.h**

```cpp
    // Tells the top bar whose menus to show: the ones of the active window, or of the desktop
    void updateMenus();

    // Whether it's the desktop (cz-desk), or one of its menus
    static bool IsDesktop(LSurface *surface);

private:
    void initMenus();

    std::shared_ptr<HNCompositor> m_heaven;
```

And implement them:

**src/Compositor.cpp**

```cpp
void Compositor::initMenus()
{
    // Null without a D-Bus session
    m_heaven = HNCompositor::GetOrMake();

    if (!m_heaven)
        return;

    // An app has menus: find which client it is, to know its name on D-Bus
    m_heaven->onClientRegistered.subscribe(this, [this](const char *privateHandle, const char *dbusId) {
        for (LClient *client : clients())
            if (client->privateHandle() == privateHandle)
                static_cast<Client*>(client)->dbusId = dbusId;

        updateMenus();
    });

    // The apps that don't use Heaven can publish theirs with the KDE protocol, if the top bar can read them
    m_heaven->onBarProtocolsChanged.subscribe(this, [this] {
        if (m_heaven->barProtocols().has(HNMenuProtocol::DBusMenu) && !wellKnownGlobals.AppMenuManager)
            createGlobal<Protocols::AppMenu::GAppMenuManager>();
    });

    // The Window menu, which the top bar adds to every app
    const auto active = [this] { return static_cast<ToplevelRole*>(seat()->activeToplevel()); };

    m_heaven->onCloseActiveClient.subscribe(this, [active] {
        if (active()) active()->close();
    });
    m_heaven->onToggleActiveClientMinimized.subscribe(this, [active] {
        if (active()) active()->setMinimized(true);
    });
    m_heaven->onToggleActiveClientMaximized.subscribe(this, [active] {
        if (active()) active()->setMaximized(!active()->isMaximized());
    });
    m_heaven->onToggleActiveClientFullscreen.subscribe(this, [active] {
        if (active()) active()->setFullscreen(!active()->isFullscreen());
    });
}
```

**src/Compositor.cpp**

```cpp
void Compositor::updateMenus()
{
    if (!m_heaven)
        return;

    LToplevelRole *window { seat()->activeToplevel() };
    LClient *app { window ? window->client() : nullptr };

    // No active window: the desktop's
    for (LSurface *surface : surfaces())
        if (!app && IsDesktop(surface))
            app = surface->client();

    if (!app)
    {
        m_heaven->setActiveClient("");
        return;
    }

    // Where its menus are, if it uses the KDE protocol. A dialog shows the ones of its window
    HNDBusMenuAddress dbusMenu;

    for (LSurface *surface { window ? window->surface() : nullptr }; surface && dbusMenu.empty(); surface = surface->parent())
        dbusMenu = { surface->appMenu().serviceName, surface->appMenu().objectPath };

    // The top bar uses the rest to find the name of the apps without menus
    pid_t pid { 0 };
    uid_t uid { 0 };
    gid_t gid { 0 };
    app->credentials(&pid, &uid, &gid);
    m_heaven->setActiveClient(static_cast<Client*>(app)->dbusId, pid, uid, gid, window ? window->appId() : "", "", dbusMenu);
}
```

**src/Compositor.cpp**

```cpp
bool Compositor::IsDesktop(LSurface *surface)
{
    while (surface && surface->parent())
        surface = surface->parent();

    return surface && surface->layerRole() && surface->layerRole()->scope() == "cz-desk";
}
```

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LClient:
    return new Client(params);
```

- The @ref CZ::LClient::privateHandle() "private handle" is a secret that only the client and the compositor know, so
  no app can pass itself off as another one.
- The scope is the name each app gives to its layer surfaces.

Call `initMenus()` in `initialized()`, before opening the apps:

**src/Compositor.cpp**

```cpp
void Compositor::initialized() noexcept
{
    // Loads the cursors, and turns on the screens, one next to the other
    LCompositor::initialized();

    initMenus();

    // The desktop, the top bar and the dock are apps
    LLauncher::launch("cz-desk");
    LLauncher::launch("cz-firmament");
    LLauncher::launch("cz-shelf");
}
```

## When to Update It

When another window is activated, in `Seat.cpp`:

**src/Seat.cpp**

```cpp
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
```

When the desktop opens, in `Surface::mappingChanged()`:

**src/Surface.cpp**

```cpp
// The desktop has just opened
if (Compositor::IsDesktop(this))
    static_cast<Compositor*>(compositor())->updateMenus();
```

And when the user clicks the desktop: its menus must be shown, so no window can be active. At the end of
`Pointer::pointerButtonEvent()`:

**src/Pointer.cpp**

```cpp
// On the desktop: no window is the active one
if (LToplevelRole *active = seat()->activeToplevel(); active && event.pressed && Compositor::IsDesktop(focus()))
    active->configureState(active->pendingConfiguration().windowState & ~CZWinActivated);
```

Include `Compositor.h` in the three files.

## GTK, Qt and Other Apps

Most apps don't use Heaven, but many can publish their menus with another protocol, made by KDE: they export them on D-Bus
(**DBusMenu**), and tell the compositor where, for each window (**org_kde_kwin_appmenu**). Firmament can read those too, so
your compositor only has to pass that address on. The code above already does it, in two places:

- `initMenus()` creates the global of the protocol, once the bar says it can read those menus. Louvre doesn't offer it by
  default because the apps that find it hide their own menu bar: without something else to show it, it'd be lost.
- `updateMenus()` sends the address, @ref CZ::LSurface::appMenu() "appMenu()". The bar uses it only if the app has no Heaven
  menus.

Apps give the address after opening the window, and can change it. Declare `appMenuChanged()` in `Surface.h`, and update the
menus:

**src/Surface.cpp**

```cpp
void Surface::appMenuChanged()
{
    // The app has just told where its menus are
    static_cast<Compositor*>(compositor())->updateMenus();
}
```

These two headers are needed in `Compositor.cpp`:

**src/Compositor.cpp**

```cpp
#include <CZ/Louvre/LGlobal.h>
```

**src/Compositor.cpp**

```cpp
#include <CZ/Louvre/Protocols/AppMenu/GAppMenuManager.h>
```

Qt apps work as they are. GTK ones need a module, [appmenu-gtk-module](https://gitlab.com/vala-panel-project/vala-panel-appmenu),
which the Cuarzo desktop includes as `cz-appmenu`.

## Try It

![The top bar has the menus of Levels Pro](https://i.imgur.com/UXQyaLP.jpg)

Click the desktop, and then the window: the menus change. Then try with an app that uses the
other protocol, like GIMP: its menus are in the bar, and not in its window.

![The top bar has the menus of GIMP](https://i.imgur.com/uyqozod.jpg)

Apps without menus, like foot, get a Window menu, which calls the functions of `initMenus()`.

Next: @ref tutorial_12_page
