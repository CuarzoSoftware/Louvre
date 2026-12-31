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
