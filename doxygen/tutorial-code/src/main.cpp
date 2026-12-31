#include "Compositor.h"
#include <CZ/Louvre/LLauncher.h>
#include <cstdio>
#include <cstdlib>

using namespace CZ;

int main()
{
    // Name of the socket the apps connect to
    setenv("CZ_LOUVRE_WAYLAND_DISPLAY", "my-compositor", 1);

    // Which portals to use, see cuarzo-portals.conf
    setenv("XDG_CURRENT_DESKTOP", "Cuarzo", 1);

    // D-Bus opens the portals: tell it too, along with the compositor they must connect to
    if (system("dbus-update-activation-environment WAYLAND_DISPLAY=my-compositor XDG_CURRENT_DESKTOP=Cuarzo") != 0)
        puts("Apps won't be able to share the screen: there's no D-Bus session");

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
