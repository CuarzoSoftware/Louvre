<img style="position:relative;margin:0px;padding:0;top:40px" src="https://i.imgur.com/cCT9KwN.png" width="104"/>
<h1 style="margin-top:0px;padding-top:0px">Louvre</h1>

<p align="left">
  <a href="https://github.com/CuarzoSoftware/Louvre/blob/main/LICENSE">
    <img src="https://img.shields.io/badge/license-LGPLv2.1-blue.svg" alt="Louvre is released under the LGPLv2.1 license." />
  </a>
  <a href="https://github.com/CuarzoSoftware/Louvre">
    <img src="https://img.shields.io/badge/version-3.0.0-brightgreen" alt="Current Louvre version." />
  </a>
</p>

> This project is part of the [Cuarzo Framework](https://cuarzosoftware.github.io/CuarzoSoftware/). Follow the instructions there to build and install it.

Louvre is a C++ library for building Wayland compositors. It uses the Factory Method pattern to provide default implementations for all major functionality and protocols, which you can gradually override.
This approach lets you see results from day one, potentially easing the learning curve while still giving you full control to create a unique, custom compositor.

> Check the releases section for stable versions. The web documentation corresponds to the latest release.

<img src="https://lh3.googleusercontent.com/pw/AIL4fc9VCmbRMl7f4ibvQqDrWpmLkXJ9W3MHHWKKE7g5oKcYSIrOut0mQEb1sDoblm9h35zUXk5zhwOwlWnM-soCtjeznhmA7yfRNqo-5a3PdwNYapM1vn4=w2400"/>

## Links

- [📖 C++ API Documentation](https://cuarzosoftware.github.io/Louvre/annotated.html)
- [🎓 Tutorial](https://cuarzosoftware.github.io/Louvre/tutorial_tmp.html)
- [🕹️ Examples](https://cuarzosoftware.github.io/Louvre/examples_page.html)
- [📦 Downloads](https://cuarzosoftware.github.io/Louvre/downloads_page.html)
- [⚙️ Environment](https://cuarzosoftware.github.io/Louvre/environment_page.html)
- [💬 Contact](https://cuarzosoftware.github.io/Louvre/contact_page.html)
- [🌟 Projects Using Louvre](https://github.com/CuarzoSoftware/Louvre/blob/gallery/README.md)
- [🎞️ Watch Video Demo](https://youtu.be/k-DuNyF1XDg?si=qvxwRTe_OIUMDudi)

## ⭐ Features

- Explicit Synchronization
- Fractional Scaling (with optional antialias)
- Direct Scanout
- VSync Control
- Gamma Correction
- Screencasting
- Hybrid-GPUs Support
- Multi-Session Support
- Double and Triple Buffering
- Persistent Clipboard
- Rootful XWayland (rootless mode is not supported, however, interesting projects such as [Wayland Transpositor](https://github.com/wayland-transpositor/wprs), [Wayland Proxy Virtwl](https://github.com/talex5/wayland-proxy-virtwl), and [Xwayland Satellite](https://github.com/Supreeeme/xwayland-satellite) can provide a rootless experience).

## 🧩 Protocols

- ext_background_effect_manager_v1
- ext_foreign_toplevel_list_v1
- ext_idle_notifier_v1
- ext_image_capture_source_v1
- ext_image_copy_capture_manager_v1
- ext_session_lock_v1
- lvr_background_blur
- lvr_invisible_region
- lvr_private_handle
- lvr_svg_path
- org_kde_kwin_appmenu
- wayland
- wl_drm
- wp_content_type_v1
- wp_cursor_shape_manager_v1
- wp_drm_lease_v1
- wp_fractional_scale_v1
- wp_linux_drm_syncobj_manager_v1
- wp_presentation
- wp_single_pixel_buffer_manager_v1
- wp_tearing_control_v1
- wp_viewporter
- xdg_activation_v1
- xdg_foreign_unstable_v1
- xdg_foreign_unstable_v2
- xdg_shell
- xdg_system_bell_v1
- zwlr_foreign_toplevel_manager_v1
- zwlr_gamma_control_v1
- zwlr_layer_shell_v1
- zwlr_output_manager_v1
- zwp_idle_inhibit_manager_v1
- zwp_linux_dmabuf_v1
- zwp_pointer_constraints_v1
- zwp_pointer_gestures_v1
- zwp_relative_pointer_v1
- zwp_tablet_v2
- zxdg_decoration_manager_v1
- zxdg_output_v1

## 🕹 Backends

- DRM/KMS
- Wayland
- Offscreen

## 💻 Graphics APIs

- OpenGL
- Raster
- Vulkan (experimental)
