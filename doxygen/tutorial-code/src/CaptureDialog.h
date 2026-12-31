#pragma once

#include <CZ/AK/AKTheme.h>
#include <CZ/AK/Effects/AKBackgroundBoxShadowEffect.h>
#include <CZ/AK/Nodes/AKButton.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKRoundSolidColor.h>
#include <CZ/AK/Nodes/AKSolidColor.h>
#include <CZ/AK/Nodes/AKText.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/Louvre/Manager/LImageCaptureSession.h>

using namespace CZ;

// Asks the user whether an app can capture a screen or a window. It covers everything else
class CaptureDialog final : public AKSolidColor
{
public:
    CaptureDialog(AKNode *parent);

    // Shows the first request without an answer, if there's one
    void sync();

    // A click or a tap. Returns false if the dialog isn't open
    bool click(SkIPoint point);

private:
    void answer(bool allow);

    // The one it's asking about
    CZWeak<LImageCaptureSession> m_session;

    // Centered on the screen with the cursor
    AKContainer m_screen { YGFlexDirectionColumn, false, this };
    AKRoundSolidColor m_card { AKTheme::WindowBackground, 12, &m_screen };
    AKBackgroundBoxShadowEffect m_shadow { 32.f, {0, 12}, 0x60000000, false, &m_card };
    AKText m_title { "", &m_card };
    AKText m_text { "Only allow it if you have just asked an app to share or record it.", &m_card };
    AKContainer m_buttons { YGFlexDirectionRow, false, &m_card };
    AKButton m_deny { "Don't Allow", &m_buttons };
    AKButton m_allow { "Allow", &m_buttons };
};
