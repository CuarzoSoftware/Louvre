#include <CZ/Louvre/Private/LCompositorPrivate.h>
#include <CZ/Louvre/Protocols/BackgroundBlur/RBackgroundBlur.h>
#include <CZ/Louvre/Protocols/BackgroundEffect/RBackgroundEffect.h>
#include <CZ/Louvre/Protocols/BackgroundEffect/GBackgroundEffectManager.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/Roles/LBackgroundBlur.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Core/CZTime.h>

using namespace CZ;

static bool s_available { true };

void LBackgroundBlur::SetAvailable(bool available) noexcept
{
    if (s_available == available)
        return;

    s_available = available;

    for (LClient *client : compositor()->clients())
        for (auto *manager : client->imp()->backgroundEffectManagerGlobals)
            manager->sendCapabilities();
}

bool LBackgroundBlur::Available() noexcept
{
    return s_available;
}

LBackgroundBlur::LBackgroundBlur(const void *params) noexcept : LFactoryObject(FactoryObjectType), m_surface(*((LSurface*)params)) {}

Protocols::BackgroundBlur::RBackgroundBlur *LBackgroundBlur::backgroundBlurResource() const noexcept
{
    return m_backgroundBlurRes;
}

Protocols::BackgroundEffect::RBackgroundEffect *LBackgroundBlur::backgroundEffectResource() const noexcept
{
    return m_backgroundEffectRes;
}

void LBackgroundBlur::handleCommit(bool sizeChanged) noexcept
{
    if (m_flags.has(Destroyed))
    {
        m_flags.remove(Destroyed);
        reset();
        return;
    }
    else if (supported())
    {
        fullPropsUpdate(sizeChanged);
    }
}

void LBackgroundBlur::fullPropsUpdate(bool sizeChanged) noexcept
{
    CZBitset<PropChanges> changesToNotify;

    changesToNotify.setFlag(RegionChanged,
        pendingProps().isEmpty != currentProps().isEmpty ||
        pendingProps().isFullSize != currentProps().isFullSize ||
        m_flags.has(RegionModified));

    if (!pendingProps().isEmpty)
    {
        if (pendingProps().isFullSize)
        {
            if (sizeChanged || pendingProps().isFullSize != currentProps().isFullSize)
            {
                pendingProps().region.setRect(
                    SkIRect::MakeSize(surface()->size()));

                changesToNotify.add(RegionChanged);
            }
        }
        else if (m_flags.has(RegionModified))
        {
            changesToNotify.add(RegionChanged);
            pendingProps().region.op(SkIRect::MakeSize(surface()->size()), SkRegion::kIntersect_Op);
        }
    }

    changesToNotify.setFlag(MaskChanged,
        pendingProps().maskType != currentProps().maskType ||
        m_flags.has(MaskModified));

    if (currentProps().colorScheme != pendingProps().colorScheme)
        changesToNotify.add(ColorSchemeChanged);

    if (currentProps().material != pendingProps().material)
        changesToNotify.add(MaterialChanged);

    if (currentProps().opacity != pendingProps().opacity)
        changesToNotify.add(OpacityChanged);

    if (currentProps().serial != pendingProps().serial)
        changesToNotify.add(SerialChanged);

    if (currentProps().state != pendingProps().state)
        changesToNotify.add(StateChanged);

    if (changesToNotify == 0)
        return;

    m_currentPropsIndex = 1 - m_currentPropsIndex;

    propsChanged(changesToNotify, pendingProps());
    pendingProps() = currentProps();
    m_flags.remove(RegionModified | MaskModified | SchemeModified | MaterialModified | OpacityModified);
}

void LBackgroundBlur::configureState(State state) noexcept
{
    if (!supported())
        return;

    // ext_background_effect_v1: no handshake
    if (!m_backgroundBlurRes)
    {
        m_pendingConfiguration.state = state;
        applyStateNow(state);
        return;
    }

    if (state == m_pendingConfiguration.state)
        return;

    updateSerial();
    m_flags.add(HasStateToSend);
    m_pendingConfiguration.state = state;
}

void LBackgroundBlur::applyStateNow(State state) noexcept
{
    // Also pending: the next commit keeps it
    pendingProps().state = state;

    if (currentProps().state == state)
        return;

    const Props prev { currentProps() };
    currentProps().state = state;
    propsChanged(StateChanged, prev);
}

void LBackgroundBlur::sendPendingConfiguration() noexcept
{
    // Only lvr_background_blur has configurations to send
    if (!m_backgroundBlurRes || !m_flags.has(HasStateToSend))
        return;

    surface()->requestNextFrame(false);

    auto &res { *m_backgroundBlurRes };

    if (m_flags.has(HasStateToSend))
        res.state(m_pendingConfiguration.state);

    res.configure(m_pendingConfiguration.serial);

    m_sentConfigurations.push_back(m_pendingConfiguration);
    m_flags.remove(HasStateToSend);
}

void LBackgroundBlur::updateSerial() noexcept
{
    if (!m_flags.has(HasStateToSend))
    {
        m_pendingConfiguration.serial = CZTime::NextSerial();
        compositor()->imp()->unlockPoll();
    }
}

void LBackgroundBlur::reset() noexcept
{
    m_pendingConfiguration.serial++;
    m_pendingConfiguration.state = Disabled;
    pendingProps() = {};
    fullPropsUpdate(false);
}
