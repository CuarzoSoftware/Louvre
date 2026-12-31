# Tutorial Compositor

The finished project of [Build a Wayland Compositor](../md/tutorial/00-index.md), a tutorial of the Cuarzo docs.

```bash
$ meson setup build
$ meson compile -C build
$ dbus-run-session ./build/my-compositor
```

It opens Desk, Firmament, Shelf and Launchpad, which are part of the Cuarzo framework. The code blocks of the tutorial are copies of these files: update both.
