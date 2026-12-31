# The code of the Wayland protocols, made from their XML (cz-protocols) with wayland-scanner. Each
# header is included as <CZ/Louvre/Protocols/NAME.h>

protocols_dir       = dependency('cz-protocols', fallback : ['cz-protocols', 'cz_protocols_dep']).get_variable('pkgdatadir')
wayland_scanner     = find_program(dependency('wayland-scanner', native : true).get_variable(pkgconfig : 'wayland_scanner'))
protocol_headers    = []
protocol_sources    = []

foreach name : [
    'appmenu',
    'content-type-v1',
    'cursor-shape-v1',
    'drm-lease-v1',
    'ext-background-effect-v1',
    'ext-foreign-toplevel-list-v1',
    'ext-idle-notify-v1',
    'ext-image-capture-source-v1',
    'ext-image-copy-capture-v1',
    'ext-session-lock-v1',
    'fractional-scale-v1',
    'idle-inhibit-unstable-v1',
    'input-method-unstable-v2',
    'linux-dmabuf-v1',
    'linux-drm-syncobj-v1',
    'lvr-background-blur',
    'lvr-invisible-region',
    'lvr-private-handle',
    'lvr-svg-path',
    'pointer-constraints-unstable-v1',
    'pointer-gestures-unstable-v1',
    'presentation-time',
    'relative-pointer-unstable-v1',
    'single-pixel-buffer-v1',
    'tablet-v2',
    'tearing-control-v1',
    'text-input-unstable-v3',
    'viewporter',
    'virtual-keyboard-unstable-v1',
    'wayland',
    'wayland-drm',
    'wlr-foreign-toplevel-management-unstable-v1',
    'wlr-gamma-control-unstable-v1',
    'wlr-layer-shell-unstable-v1',
    'wlr-output-management-unstable-v1',
    'xdg-activation-v1',
    'xdg-decoration-unstable-v1',
    'xdg-foreign-unstable-v1',
    'xdg-foreign-unstable-v2',
    'xdg-output-unstable-v1',
    'xdg-shell',
    'xdg-system-bell-v1',
]
    protocol_headers += custom_target(name + '-header',
        input : protocols_dir / (name + '.xml'),
        output : name + '.h',
        command : [wayland_scanner, 'server-header', '@INPUT@', '@OUTPUT@'],
        install : true,
        install_dir : HEADERS_INSTALL_DIR / 'Protocols')
    protocol_sources += custom_target(name + '-code',
        input : protocols_dir / (name + '.xml'),
        output : name + '.c',
        command : [wayland_scanner, 'private-code', '@INPUT@', '@OUTPUT@'])
endforeach

# The Wayland backend is a client of another compositor
foreach name : ['xdg-shell', 'xdg-decoration-unstable-v1']
    protocol_headers += custom_target(name + '-client-header',
        input : protocols_dir / (name + '.xml'),
        output : name + '-client.h',
        command : [wayland_scanner, 'client-header', '@INPUT@', '@OUTPUT@'],
        install : true,
        install_dir : HEADERS_INSTALL_DIR / 'Protocols')
endforeach
