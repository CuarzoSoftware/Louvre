# 15. Background Blur (LBackgroundBlur) {#tutorial_15_page}

Some apps make a part of their windows translucent, like a sidebar or a menu, and ask the compositor to
**blur** what's behind, so that the text can still be read. This is a menu of the top bar, before and after this chapter:

![A solid menu, and a translucent one with background blur](https://i.imgur.com/uX4DqSi.jpg)

Until now the apps couldn't ask for it, because you removed that global in @ref tutorial_03_page. Delete
`createGlobalsRequest()` from `Compositor.h` and `Compositor.cpp`, and it's available again.

The app only says what it wants, through CZ::LBackgroundBlur:

| Property | What it is |
|---|---|
| `region` | The part of the surface with blur |
| `maskType` | A shape that clips it, e.g. a rectangle with rounded corners |
| `colorScheme` | Whether the app is in light or dark mode |
| `material` | How strong the blur is, and the color on top of it. Optional |
| `opacity` | Used by the app to fade it in and out |

There's one per surface, and drawing it is up to you. Kay already has the effect, CZ::AKBackgroundBlurEffect,
so it's only a matter of copying those properties to it:

**src/BackgroundBlur.h**

```cpp
#pragma once

#include <CZ/AK/Effects/AKBackgroundBlurEffect.h>
#include <CZ/Louvre/Roles/LBackgroundBlur.h>

using namespace CZ;

// The blur behind a surface, or behind a part of it
class BackgroundBlur final : public LBackgroundBlur
{
public:
    using LBackgroundBlur::LBackgroundBlur;

    void configureRequest() override;
    void propsChanged(CZBitset<PropChanges> changes, const Props &prevProps) override;

private:
    void updateMaterial();

    AKBackgroundBlurEffect m_effect;
};
```

**src/BackgroundBlur.cpp**

```cpp
#include "BackgroundBlur.h"
#include "Surface.h"

void BackgroundBlur::configureRequest()
{
    // The app can make its background translucent: it'll be blurred
    configureState(Enabled);
}

void BackgroundBlur::propsChanged(CZBitset<PropChanges> changes, const Props &)
{
    // Which part of the surface
    if (changes.has(RegionChanged))
        m_effect.setRegion(props().region);

    // And its shape, e.g. the rounded corners of a menu
    if (changes.has(MaskChanged))
    {
        if (props().maskType == RoundRect)
            m_effect.setRoundRectClip(props().roundRectMask);
        else if (props().maskType == SVGPath)
            m_effect.setPathClip(props().svgPathMask);
        else
            m_effect.clearClip();
    }

    if (changes.has(ColorSchemeChanged))
        m_effect.setColorScheme(props().colorScheme);

    if (changes.has(MaterialChanged))
        updateMaterial();

    if (changes.has(OpacityChanged))
        m_effect.setOpacity(props().opacity);

    // Behind the image of the surface
    AKImage &image { static_cast<Surface*>(surface())->view.image };

    if (visible())
        image.addBackgroundEffect(&m_effect);
    else
        image.removeBackgroundEffect(&m_effect);
}

void BackgroundBlur::updateMaterial()
{
    using Effect = AKBackgroundBlurEffect;

    if (const auto &material { props().material })
    {
        // The app chose it for the color scheme it's using
        m_effect.setBlurRadius(material->radius);
        m_effect.setMaterial(CZColorScheme::Light, { material->saturation, material->tint });
        m_effect.setMaterial(CZColorScheme::Dark, { material->saturation, material->tint });
    }
    else
    {
        m_effect.setBlurRadius(Effect::DefaultBlurRadius);
        m_effect.setMaterial(CZColorScheme::Light, Effect::DefaultLightMaterial);
        m_effect.setMaterial(CZColorScheme::Dark, Effect::DefaultDarkMaterial);
    }
}
```

- `configureRequest()` is called when the app asks for blur. If you answer `Disabled`, the app keeps its solid
  background. That's useful for an option to reduce the transparency, or to save battery.
- `propsChanged()` is called when the app changes something, and tells what.
- A background effect is drawn right behind its node, over everything that's below. Here the node is the image
  of the surface.

As always, create it in `Compositor.cpp`:

**src/Compositor.cpp**

```cpp
case LFactoryObject::Type::LBackgroundBlur:
    return new BackgroundBlur(params);
```

And tell the apps which shapes you can draw, at the beginning of `initialized()`. By default there are none, and
apps aren't allowed to use them:

**src/Compositor.cpp**

```cpp
// The shapes the apps can give to the blur behind them
LBackgroundBlur::MaskCaps.set(LBackgroundBlur::RoundRectMaskCap | LBackgroundBlur::SVGPathMaskCap);
```

Include `BackgroundBlur.h` there, and add `src/BackgroundBlur.cpp` to `meson.build`.

The top bar, the dock and Launchpad get it right away, and so does any app made with @ref module_marco "Marco".
Drag a window behind the dock: the blur follows it. It's only calculated again when that changes, so it costs nothing while everything is still.

> The blur needs the scene of @ref tutorial_13_page. To do it with your own rendering, draw what's behind the
> surface into a smaller image, blur it, and draw it before the surface.

Next: @ref tutorial_16_page
