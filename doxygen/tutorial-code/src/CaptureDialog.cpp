#include "CaptureDialog.h"
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LImageCaptureManager.h>
#include <CZ/Louvre/Roles/LToplevelRole.h>
#include <CZ/Louvre/Seat/LOutput.h>

CaptureDialog::CaptureDialog(AKNode *parent) : AKSolidColor(0x40000000, parent)
{
    // Over all the screens
    layout().setPositionType(YGPositionTypeAbsolute);
    layout().setWidthPercent(100.f);
    layout().setHeightPercent(100.f);
    setVisible(false);

    m_screen.layout().setPositionType(YGPositionTypeAbsolute);
    m_screen.layout().setJustifyContent(YGJustifyCenter);
    m_screen.layout().setAlignItems(YGAlignCenter);

    m_card.layout().setWidth(320.f);
    m_card.layout().setPadding(YGEdgeAll, 20.f);
    m_card.layout().setGap(YGGutterAll, 10.f);

    m_title.setFontSize(15.f);
    m_title.setFontStyle(SkFontStyle::Bold());
    m_text.setFontSize(12.f);
    m_text.setTextColor(AKTheme::SecondaryLabel);

    for (AKText *text : { &m_title, &m_text })
        text->setWraps(true);

    m_buttons.layout().setMargin(YGEdgeTop, 6.f);
    m_buttons.layout().setGap(YGGutterAll, 8.f);
    m_deny.setStyle(AKButton::Style::Secondary);

    for (AKButton *button : { &m_deny, &m_allow })
    {
        button->layout().setFlexGrow(1.f);
        button->layout().setFlexBasis(0.f);
        button->layout().setHeight(28.f);
    }
}

void CaptureDialog::sync()
{
    // Still waiting for the answer
    if (m_session && m_session->state() == LImageCaptureSession::Pending)
        return;

    m_session.reset();

    for (LImageCaptureSession *session : imageCaptureManager()->sessions())
    {
        if (session->state() == LImageCaptureSession::Pending)
        {
            m_session.reset(session);
            break;
        }
    }

    // Not the cursor of this node, but the one of the compositor
    LOutput *output { CZ::cursor()->output() };
    setVisible(m_session && output);

    if (!visible())
        return;

    if (LToplevelRole *window = m_session->toplevel())
        m_title.setText("An app wants to see the window “" + window->title() + "”");
    else
        m_title.setText("An app wants to see your screen");

    const SkIRect screen { output->rect() };
    m_screen.layout().setPosition(YGEdgeLeft, screen.x());
    m_screen.layout().setPosition(YGEdgeTop, screen.y());
    m_screen.layout().setWidth(screen.width());
    m_screen.layout().setHeight(screen.height());
}

bool CaptureDialog::click(SkIPoint point)
{
    if (!visible())
        return false;

    if (m_allow.worldRect().contains(point.x(), point.y()))
        answer(true);
    else if (m_deny.worldRect().contains(point.x(), point.y()))
        answer(false);

    return true;
}

void CaptureDialog::answer(bool allow)
{
    if (!m_session)
        return;

    LClient *client { m_session->client() };
    LToplevelRole *window { m_session->toplevel() };

    // An app that wants several screens makes a request for each one: ask only once
    const auto sessions { imageCaptureManager()->sessions() };

    for (LImageCaptureSession *session : sessions)
    {
        if (session->client() != client || session->toplevel() != window)
            continue;

        if (session->state() != LImageCaptureSession::Pending)
            continue;

        if (allow)
            session->accept();
        else
            session->stop();
    }

    compositor()->repaintAllOutputs();
}
