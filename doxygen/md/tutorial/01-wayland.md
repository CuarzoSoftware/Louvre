# 1. Wayland and Louvre in Five Minutes {#tutorial_01_page}

## Wayland

In Wayland there are two kinds of programs:

- **Clients**: the apps. Each one draws its own windows into images.
- The **compositor**: receives those images, decides where each one goes, and draws them on the
  screens. It also reads the keyboard and the mouse, and decides which app gets each event.

They talk through a socket. There's no other program in between: the compositor *is* the desktop.

Clients can't do much on their own. They don't know where their windows are, and can't move or
maximize them: they **ask**, and the compositor decides.

## Surfaces and Roles

A **surface** is an image made by a client, updated every time it draws something. What it's *for* is
its **role**:

| Role | Used for | Class |
|---|---|---|
| Toplevel | Windows | CZ::LToplevelRole |
| Popup | Menus and tooltips | CZ::LPopupRole |
| Subsurface | A part of another surface, e.g. a video | CZ::LSubsurfaceRole |
| Layer | Panels, wallpapers and launchers | CZ::LLayerRole |
| Cursor | The mouse cursor | CZ::LCursorRole |
| Drag and drop icon | What's shown next to the cursor while dragging | CZ::LDNDIconRole |
| Session lock | Lock screens | CZ::LSessionLockRole |

A surface is **mapped** when it has a role and an image: only then should it be shown.

## Outputs and the Seat

An **output** is a screen (CZ::LOutput). All of them share one coordinate system: with two
1920x1080 screens side by side, the first one is at (0, 0) and the second one at (1920, 0).

The **seat** (CZ::LSeat) is the person in front of them: a @ref CZ::LPointer "pointer", a
@ref CZ::LKeyboard "keyboard", a @ref CZ::LTouch "touchscreen" and the outputs.

## Louvre

Louvre implements all of that, and calls a **virtual method** each time there's something to decide.
Every method has a default implementation, so an empty project is already a working compositor.
Building yours means overriding the ones you want to behave differently, which is what the next
chapters do.

> The reference of each virtual method includes the code of its default implementation: it's the best
> starting point to write yours. See, for example, CZ::LPointer::pointerButtonEvent().

Next: @ref tutorial_02_page
