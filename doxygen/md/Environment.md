# ⚙️ Environment Variables {#environment_page}

| Variable | Description |
|---|---|
| `CZ_LOUVRE_LOG_LEVEL` | Messages printed: `0` Silent, `1` Fatal, `2` Error (default), `3` Warning, `4` Info, `5` Debug, `6` Trace. |
| `CZ_LOUVRE_WAYLAND_DISPLAY` | Name of the Wayland socket clients connect to. |
| `WAYLAND_DISPLAY` | When set before launching the compositor, Louvre runs nested with its Wayland backend. |
| `CZ_LOUVRE_ENABLE_LIBSEAT` | `0` disables [libseat](https://github.com/kennylevinsen/seatd) (no multi-session support); allows launching from SSH, which is useful to debug the DRM backend. |
| `CZ_LOUVRE_FREEZE_WATCHDOG_MS` | Debugging: dumps the stacks of the compositor's threads when the main loop is blocked longer than this many milliseconds. |
| `XKB_DEFAULT_RULES`, `XKB_DEFAULT_MODEL`, `XKB_DEFAULT_LAYOUT`, `XKB_DEFAULT_VARIANT`, `XKB_DEFAULT_OPTIONS` | Default keymap when the compositor doesn't set one with CZ::LKeyboard (see the [xkbcommon documentation](https://xkbcommon.org/doc/current/structxkb__rule__names.html)). |

Rendering and displays are handled by Ream and SRM, which have
[their own variables](https://cuarzosoftware.github.io/Cuarzo/environment_page.html), e.g. to choose
between OpenGL and Vulkan.
