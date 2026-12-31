# 4. Surfaces (LSurface) {#tutorial_04_page}

CZ::LSurface is the image of an app, and everything Louvre knows about it: its
@ref CZ::LSurface::size() "size", its @ref CZ::LSurface::pos() "position", its
@ref CZ::LSurface::role() "role"... By default new windows open at the center of the screen, one on top of
the other. Here each one is placed a bit further than the last.

**src/Surface.h**

```cpp
#pragma once

#include <CZ/Louvre/Roles/LSurface.h>

using namespace CZ;

class Surface final : public LSurface
{
public:
    using LSurface::LSurface;

    void mappingChanged() override;
};
```

**src/Surface.cpp**

```cpp
#include "Surface.h"

void Surface::mappingChanged()
{
    // Repaints the screens, and centers the new windows
    LSurface::mappingChanged();

    if (!mapped() || !toplevel())
        return;

    // Each new window 30 px further than the previous one, starting over every 5
    static int count { 0 };
    const int offset { count++ % 5 * 30 };
    setPos(pos() + SkIPoint(offset, offset));
}
```

@ref CZ::LSurface::mappingChanged() "mappingChanged()" is called when a surface should start or stop
being shown. All kinds of surfaces go through here, so @ref CZ::LSurface::toplevel() "toplevel()", which
is null if it isn't a window, tells them apart.

Louvre has to create your class instead of its own:

**src/Compositor.cpp**

```cpp
LFactoryObject *Compositor::createObjectRequest(LFactoryObject::Type type, const void *params)
{
    switch (type)
    {
    case LFactoryObject::Type::LSurface:
        return new Surface(params);
    default:
        // Louvre creates its own class
        return nullptr;
    }
}
```

Include `Surface.h` there, and add `src/Surface.cpp` to `meson.build`. From now on, do the same with each new
class.

Open an app, and a few terminals with F1:

![Windows in cascade](https://i.imgur.com/wvW8Yjy.jpg)

Next: @ref tutorial_05_page
