# 2. Setting Up the Project {#tutorial_02_page}

Create a folder with these two files:

**meson.build**

```meson
project('my-compositor', 'cpp',
    version : '0.1.0',
    default_options : ['cpp_std=c++20', 'warning_level=2'])

sources = files(
    'src/main.cpp')

dependencies = [
    dependency('cz-louvre')]

executable('my-compositor', sources, dependencies : dependencies)
```

**src/main.cpp**

```cpp
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLauncher.h>
#include <cstdlib>

using namespace CZ;

int main()
{
    // Name of the socket the apps connect to
    setenv("CZ_LOUVRE_WAYLAND_DISPLAY", "my-compositor", 1);

    // Process used to launch apps, must be started before the compositor
    LLauncher::startDaemon();

    LCompositor compositor;

    if (!compositor.start())
        return 1;

    // Waits for events and handles them, until compositor.finish() is called
    while (compositor.state() != LCompositor::Uninitialized)
        compositor.dispatch(-1);

    return 0;
}
```

And build it:

```bash
$ meson setup build
$ meson compile -C build
```

That's a complete compositor, made only of Louvre's defaults. There are two ways to run it.

## Nested

From a terminal of your current Wayland desktop, it runs inside a window. It's the fastest way to try
your changes:

```bash
$ ./build/my-compositor
```

Click the window and press **F1** to open a terminal (foot) in it. To open any other app, tell it which
compositor to connect to from another terminal, e.g. [Levels Pro](https://github.com/CuarzoSoftware/Levels-Pro):

```bash
$ WAYLAND_DISPLAY=my-compositor cz-levels-pro
```

![The compositor running inside another one (Crystals), with Levels Pro in it](https://i.imgur.com/C2X2eRt.jpg)

> Your desktop keeps some shortcuts and gestures for itself, and there's always a single screen: use a
> TTY to test those.

## From a TTY

Here the compositor controls the screens and the input devices by itself, like any desktop:

1. Press **Ctrl + Alt + F3** to go to another TTY, and log in. If that one is busy, try F4, F5...
2. Run the same command. Save the logs in a file, since they'd be hidden behind the compositor:

```bash
$ ./build/my-compositor > log.txt 2>&1
```

**Ctrl + Alt + F1...F10** switches between TTYs, also while the compositor is running: that's how to
go back to your desktop, usually in F1 or F2.

Louvre uses the parent compositor if `WAYLAND_DISPLAY` is set, and the hardware otherwise. If it
doesn't start, look for `Fatal` in the logs and see @ref troubleshooting_page.

## Default Shortcuts

| Shortcut | Action |
|---|---|
| F1 | Opens foot |
| Ctrl + Shift + Esc | Quits the compositor |
| Ctrl + Q | Closes the app |
| Ctrl + M | Minimizes the window |

For more details in the logs, set `CZ_LOUVRE_LOG_LEVEL=4`. The keyboard layout is set with
`XKB_DEFAULT_LAYOUT`, e.g. `XKB_DEFAULT_LAYOUT=latam`. See all of them in @ref environment_page.

Next: @ref tutorial_03_page
