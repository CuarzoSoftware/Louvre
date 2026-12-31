project('my-compositor', 'cpp',
    version : '0.1.0',
    default_options : ['cpp_std=c++20', 'warning_level=2'])

sources = files(
    'src/BackgroundBlur.cpp',
    'src/CaptureDialog.cpp',
    'src/CaptureManager.cpp',
    'src/Compositor.cpp',
    'src/Decoration.cpp',
    'src/Keyboard.cpp',
    'src/LayerRole.cpp',
    'src/main.cpp',
    'src/MinimizeAnimation.cpp',
    'src/Output.cpp',
    'src/Pointer.cpp',
    'src/PopupRole.cpp',
    'src/Scene.cpp',
    'src/Seat.cpp',
    'src/Surface.cpp',
    'src/SurfaceView.cpp',
    'src/ToplevelRole.cpp',
    'src/Touch.cpp')

dependencies = [
    dependency('cz-louvre'),
    dependency('cz-heaven-compositor'),
    dependency('cz-kay'),
    dependency('libinput')]

executable('my-compositor', sources, dependencies : dependencies)
