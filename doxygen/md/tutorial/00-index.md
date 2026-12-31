# Tutorial: Build a Wayland Compositor {#tutorial_page}

This tutorial builds a small desktop from scratch with @ref module_louvre "Louvre", one class at a
time. You don't need to know anything about Wayland or Louvre, only C++.

![The finished compositor](https://i.imgur.com/0UWlaVu.jpg)

## The Goal

At the end you'll have a small version of [Crystals](https://github.com/CuarzoSoftware/cz-crystals), the compositor of the
Cuarzo desktop, in about 2100 lines. It uses the same apps as Crystals for everything around the windows:

- **Desk**: the wallpaper and the icons of the desktop.
- **Firmament**: the top bar, with the menus of the active app.
- **Shelf**: the dock.
- **Launchpad**: the launcher.

You write what holds them together. Your compositor will:

- Move, resize, minimize and **maximize** windows, and show them in **fullscreen**.
- Be used with a mouse, a touchpad, a keyboard and a touchscreen.
- Handle several screens, plugged and unplugged at any time.
- Tell the top bar whose menus to show, with @ref module_heaven "Heaven".
- Draw title bars, shadows and animations, repainting only what changes, with @ref module_kay "Kay".
- Blur what's behind the bar, the dock and the menus, and minimize windows into the dock.
- Let apps **share the screen**, asking the user first.

It runs in a window of your current desktop, or on its own from a TTY. Workspaces, notifications, tabs and snapping
are left out, to keep it short.

## Chapters

Each chapter ends with a compositor that works, so you can stop and play with it at any point.

| Chapter | What you get |
|---|---|
| @subpage tutorial_01_page | The few concepts everything else is built on |
| @subpage tutorial_02_page | A compositor that runs, nested and from a TTY |
| @subpage tutorial_03_page | Your own `LCompositor` |
| @subpage tutorial_04_page | Control over where windows appear |
| @subpage tutorial_05_page | Maximized and fullscreen windows, and focus |
| @subpage tutorial_06_page | Tap to click, screens unplugged, next window focused |
| @subpage tutorial_07_page | Keyboard shortcuts |
| @subpage tutorial_08_page | Windows moved and resized with the mouse |
| @subpage tutorial_09_page | A three-finger gesture |
| @subpage tutorial_10_page | The desktop, the top bar, the dock and the launcher |
| @subpage tutorial_11_page | The menus of the active app in the top bar |
| @subpage tutorial_12_page | Your own rendering |
| @subpage tutorial_13_page | A scene that repaints only what changes |
| @subpage tutorial_14_page | Title bars, shadows and animations |
| @subpage tutorial_15_page | Blur behind menus and sidebars |
| @subpage tutorial_16_page | Windows that fly to the dock |
| @subpage tutorial_17_page | Apps that share the screen, if the user allows it |
| @subpage tutorial_18_page | Ideas to continue |

## Before Starting

Install the framework (see @ref building_page). It includes the apps above. You'll also need a terminal, `foot`, which
every distribution has:

```bash
$ sudo dnf install foot     # Fedora
$ sudo apt install foot     # Debian
$ sudo pacman -S foot       # Arch
```

The [finished project](https://github.com/CuarzoSoftware/Louvre/tree/main/doxygen/tutorial-code) is in the Louvre repository, in case you get lost.

Next: @ref tutorial_01_page
