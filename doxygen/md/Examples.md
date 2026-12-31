# 🕹️ Examples {#examples_page}

## cz-louvre-default

What Louvre does when nothing is overridden: a basic compositor to use applications, in
[one short file](https://github.com/CuarzoSoftware/Louvre/blob/main/src/examples/cz-louvre-default/main.cpp).
It's built and installed with Louvre.

```bash
$ cz-louvre-default
```

Run it from a terminal of your desktop to open it in a window, or from a TTY (`Ctrl + Alt + F3`)
to use the whole screen.

| Shortcut | Action |
|---|---|
| `F1` | Opens a terminal ([foot](https://codeberg.org/dnkl/foot)) |
| `Ctrl + Q` | Disconnects the focused app |
| `Ctrl + M` | Minimizes the focused window |
| `Ctrl + Shift + T` | Changes the transform of the screen the cursor is on |
| `Ctrl + Shift + Esc` | Quits |
| `Ctrl + Alt + [F1, ..., F10]` | Switches to another TTY |

## The tutorial's compositor

A small desktop with title bars, shadows, animations, panels and touch gestures, drawn with Kay.
@ref tutorial_page explains it step by step, and the
[finished project](https://github.com/CuarzoSoftware/Louvre/tree/main/doxygen/tutorial-code) is in this repository.

## Crystals

[Crystals](https://github.com/CuarzoSoftware/Crystals) is the compositor of the Cuarzo desktop: a
complete one, to see how the harder parts are done.
