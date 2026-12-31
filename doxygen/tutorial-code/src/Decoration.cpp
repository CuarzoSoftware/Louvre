#include "Compositor.h"
#include "Decoration.h"
#include "Surface.h"
#include "ToplevelRole.h"

Decoration::Decoration(Surface &surface, AKNode *parent) : AKContainer(YGFlexDirectionColumn, false, parent), m_surface(surface)
{
    // Around the content of the window: the title bar is above it, and the shadow surrounds both
    layout().setPositionType(YGPositionTypeAbsolute);
    layout().setPosition(YGEdgeTop, -TitleBarHeight);
    layout().setPosition(YGEdgeBottom, 0.f);
    layout().setWidthPercent(100.f);

    m_bar.layout().setHeight(TitleBarHeight);
    m_bar.layout().setJustifyContent(YGJustifyCenter);
    m_bar.layout().setAlignItems(YGAlignCenter);

    // Only the title bar and its buttons get input
    setPassive();
    m_title.setPassive();

    int x { 10 };

    for (AKWindowButton *button : { &m_close, &m_minimize, &m_maximize })
    {
        button->layout().setPositionType(YGPositionTypeAbsolute);
        button->layout().setPosition(YGEdgeLeft, x);
        button->layout().setPosition(YGEdgeTop, 8.f);
        x += 20;
    }
}

Decoration *Decoration::At(SkIPoint point)
{
    // The topmost node there: it's part of a decoration if one of its parents is one
    AKNode *node { static_cast<Compositor*>(compositor())->scene->scene->nodeAt(SkPoint::Make(point.x(), point.y())) };

    for (; node; node = node->parent())
        if (auto *decoration = dynamic_cast<Decoration*>(node))
            return decoration->window() ? decoration : nullptr;

    return nullptr;
}

ToplevelRole *Decoration::window() const
{
    return static_cast<ToplevelRole*>(m_surface.toplevel());
}

void Decoration::sync()
{
    const bool active { window()->isActivated() };
    const int corner { window()->isMaximized() ? 0 : 10 };
    const CZBorderRadius radius(corner, corner, 0, 0);

    m_title.setText(window()->title());
    m_title.setTextColor(active ? 0xFF303030 : 0xFFA0A0A0);
    m_bar.setBackgroundColor(active ? 0xFFE8E8E8 : 0xFFF6F6F6);
    m_bar.setBorderRadius(radius);
    m_shadow.setBorderRadius(radius);
    m_shadow.setOpacity(active ? 1.f : 0.5f);
    m_shadow.setVisible(!window()->isMaximized());

    for (AKWindowButton *button : { &m_close, &m_minimize, &m_maximize })
    {
        if (button == m_pressed)
            button->setState(AKWindowButton::Pressed);
        else if (hovered)
            button->setState(AKWindowButton::Hover);
        else
            button->setState(active ? AKWindowButton::Normal : AKWindowButton::Disabled);
    }
}

bool Decoration::press(SkIPoint point)
{
    m_pressed = buttonAt(point);

    if (m_pressed)
        return false;

    if (m_doubleClick.press())
    {
        window()->setMaximized(!window()->isMaximized());
        return false;
    }

    return true;
}

void Decoration::release(SkIPoint point)
{
    AKWindowButton *button { m_pressed };
    m_pressed = nullptr;

    // Released somewhere else: the user changed their mind
    if (!button || button != buttonAt(point))
        return;

    if (button == &m_close)
        window()->close();
    else if (button == &m_minimize)
        window()->setMinimized(true);
    else
        window()->setMaximized(!window()->isMaximized());
}

AKWindowButton *Decoration::buttonAt(SkIPoint point)
{
    for (AKWindowButton *button : { &m_close, &m_minimize, &m_maximize })
        if (button->worldRect().contains(point.x(), point.y()))
            return button;

    return nullptr;
}
