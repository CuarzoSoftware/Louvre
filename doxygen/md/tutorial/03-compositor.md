# 3. The Compositor (LCompositor) {#tutorial_03_page}

CZ::LCompositor is the main class: it starts everything, and creates the rest of the objects.
Start by making your own.

**src/Compositor.h**

```cpp
#pragma once

#include <CZ/Louvre/LCompositor.h>

using namespace CZ;

class Compositor final : public LCompositor
{
public:
    bool createGlobalsRequest() override;
    void initialized() noexcept override;
    LFactoryObject *createObjectRequest(LFactoryObject::Type type, const void *params) override;
};
```

**src/Compositor.cpp**

```cpp
#include "Compositor.h"
#include <CZ/Louvre/LLauncher.h>

bool Compositor::createGlobalsRequest()
{
    // What the apps can use: everything Louvre supports
    if (!LCompositor::createGlobalsRequest())
        return false;

    // Except background blur, until there's something that draws it
    removeGlobal(wellKnownGlobals.LvrBackgroundBlurManager);
    return true;
}

void Compositor::initialized() noexcept
{
    // Loads the cursors, and turns on the screens, one next to the other
    LCompositor::initialized();

    LLauncher::launch("foot");
}

LFactoryObject *Compositor::createObjectRequest(LFactoryObject::Type type, const void *params)
{
    CZ_UNUSED(type)
    CZ_UNUSED(params)

    // nullptr: Louvre creates its own class
    return nullptr;
}
```

- @ref CZ::LCompositor::createGlobalsRequest() "createGlobalsRequest()" chooses what the apps can use. Each feature is a
  **global**, and by default they get almost all the ones Louvre supports. Background blur is the only one of them that
  needs you to draw something, so it's removed for now: without it, apps use solid colors instead of translucent ones. It comes
  back in @ref tutorial_15_page.
- @ref CZ::LCompositor::initialized() "initialized()" is called once, when everything is ready. The
  default implementation loads the cursors and turns on the screens, so call it and then open a
  terminal.
- @ref CZ::LCompositor::createObjectRequest() "createObjectRequest()" is called **each time Louvre is about to
  create an object**: a surface, a window, a screen... Return an instance of your own class, or `nullptr`
  to use Louvre's. Every chapter from now on adds a class here.

> Always open apps with CZ::LLauncher, and not with `fork()` or `system()`: they'd inherit things from
> the compositor that they shouldn't.

Use the new class in `main.cpp`:

**src/main.cpp**

```cpp
#include "Compositor.h"
#include <CZ/Louvre/LLauncher.h>
#include <cstdlib>

using namespace CZ;

int main()
{
    // Name of the socket the apps connect to
    setenv("CZ_LOUVRE_WAYLAND_DISPLAY", "my-compositor", 1);

    // Process used to launch apps, must be started before the compositor
    LLauncher::startDaemon();

    Compositor compositor;

    if (!compositor.start())
        return 1;

    // Waits for events and handles them, until compositor.finish() is called
    while (compositor.state() != Compositor::Uninitialized)
        compositor.dispatch(-1);

    return 0;
}
```

And add the new file to the project. You'll have to do this for each new class:

**meson.build**

```meson
sources = files(
    'src/Compositor.cpp',
    'src/main.cpp')
```

Run it: now the terminal opens by itself.

Next: @ref tutorial_04_page
