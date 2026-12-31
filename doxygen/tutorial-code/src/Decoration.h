#pragma once

#include <CZ/AK/Effects/AKBackgroundBoxShadowEffect.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/AK/Nodes/AKWindowButton.h>
#include <CZ/Core/CZDoubleClick.h>

using namespace CZ;

class Surface;
class ToplevelRole;

// Title bar and shadow of a window
class Decoration final : public AKContainer
{
public:
    static constexpr int TitleBarHeight { 28 };

    Decoration(Surface &surface, AKNode *parent);

    // The title bar at the given point, or null
    static Decoration *At(SkIPoint point);

    // Copies the state of the window
    void sync();

    // A press on the title bar. Returns true if it should move the window
    bool press(SkIPoint point);
    void release(SkIPoint point);

    // It may be null while the window is being closed
    ToplevelRole *window() const;

    bool hovered { false };

private:
    AKWindowButton *buttonAt(SkIPoint point);

    Surface &m_surface;
    AKBackgroundBoxShadowEffect m_shadow { 24.f, {0, 10}, 0x80000000, false, this };
    AKRoundSolidColor m_bar { SK_ColorWHITE, 0, this };
    AKText m_title { "", &m_bar };
    AKWindowButton m_close { AKWindowButton::Close, &m_bar };
    AKWindowButton m_minimize { AKWindowButton::Minimize, &m_bar };
    AKWindowButton m_maximize { AKWindowButton::Maximize, &m_bar };
    AKWindowButton *m_pressed { nullptr };
    CZDoubleClick m_doubleClick;
};
