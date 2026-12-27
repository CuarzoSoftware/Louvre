#include <CZ/Louvre/Protocols/Tablet/RTabletTool.h>
#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Seat/LTabletTool.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LPointer.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Core/CZCore.h>
#include <CZ/Core/CZTabletToolSample.h>
#include <CZ/Core/Events/CZPointerButtonEvent.h>
#include <CZ/Core/Events/CZPointerMoveEvent.h>
#include <CZ/Core/Events/CZPointerScrollEvent.h>
#include <CZ/Core/Events/CZTabletToolButtonEvent.h>
#include <CZ/Core/Events/CZTabletToolEnterEvent.h>
#include <CZ/Core/Events/CZTabletToolMoveEvent.h>
#include <CZ/Core/Events/CZTabletToolTipEvent.h>
#include <linux/input-event-codes.h>
#include <algorithm>

using namespace CZ;

// A pointer event made from one of the tool
template<class T>
static T MakePointerEvent(const CZInputEvent &event) noexcept
{
    T e {};
    e.ms = event.ms;
    e.us = event.us;
    e.device = event.device;
    e.pen = event.pen;
    return e;
}

// Another event of the tool, with the time and state of its last one
template<class T>
static T MakeToolEvent(const LTabletTool &tool, UInt32 ms) noexcept
{
    T e {};
    e.ms = ms;
    e.us = UInt64(ms) * 1000;
    e.device = tool.device();
    e.pen = tool.sample();
    return e;
}

LTabletTool::LTabletTool(std::shared_ptr<CZTabletTool> tool) noexcept : m_tool(std::move(tool))
{
    m_focus.setOnDestroyCallback([this](LSurface*) { leaveFocus(); });
}

LTabletTool::~LTabletTool() noexcept
{
    notifyDestruction();

    for (auto *res : m_resources)
        res->removed();
}

LOutput *LTabletTool::output() const noexcept
{
    // It may have been uninitialized meanwhile
    const auto &outputs { compositor()->outputs() };
    return std::find(outputs.begin(), outputs.end(), m_output.get()) == outputs.end() ? nullptr : m_output.get();
}

bool LTabletTool::isSupportedBy(const LClient *client) const noexcept
{
    return std::any_of(m_resources.begin(), m_resources.end(), [this, client](const auto *res) {
        return res->client() == client && res->findTablet(m_device.get());
    });
}

void LTabletTool::leaveFocus() noexcept
{
    for (auto *res : m_resources)
        res->proximityOut(m_ms);
}

void LTabletTool::setFocus(LSurface *surface) noexcept
{
    if (surface && (!m_sample || !isSupportedBy(surface->client())))
        surface = nullptr;

    if (m_focus == surface)
        return;

    leaveFocus();
    m_focus.reset(surface);

    if (!surface)
        return;

    auto enter { MakeToolEvent<CZTabletToolEnterEvent>(*this, m_ms) };
    enter.pos = m_globalPos - SkPoint::Make(surface->rolePos().x(), surface->rolePos().y());

    auto down { MakeToolEvent<CZTabletToolTipEvent>(*this, m_ms) };
    down.down = true;

    // The wheel only has changes
    CZBitset<CZTabletToolSample::Axis> axes { CZTabletToolSample::Position };
    axes.add(CZTabletToolSample::Pressure | CZTabletToolSample::Distance | CZTabletToolSample::Tilt |
             CZTabletToolSample::Rotation | CZTabletToolSample::Slider);

    for (auto *res : m_resources)
    {
        if (res->client() != surface->client())
            continue;

        auto *tablet { res->findTablet(m_device.get()) };

        if (!tablet)
            continue;

        res->proximityIn(enter, tablet, surface->surfaceResource());
        res->axes(*m_sample, axes, enter.pos);

        if (m_down)
            res->down(down);

        for (UInt32 button : m_pressedButtons)
        {
            auto e { MakeToolEvent<CZTabletToolButtonEvent>(*this, m_ms) };
            e.button = button;
            e.pressed = true;
            res->button(e);
        }

        res->frame(m_ms);
    }
}

void LTabletTool::sendMoveEvent(const CZTabletToolMoveEvent &event) noexcept
{
    if (!m_focus || !event.pen)
        return;

    const SkPoint pos { m_globalPos - SkPoint::Make(m_focus->rolePos().x(), m_focus->rolePos().y()) };

    for (auto *res : m_resources)
        if (res->entered() && res->axes(*event.pen, event.pen->changedAxes, pos))
            res->frame(event.ms);
}

void LTabletTool::sendTipEvent(const CZTabletToolTipEvent &event) noexcept
{
    for (auto *res : m_resources)
    {
        if (!res->entered())
            continue;

        if (event.down)
            res->down(event);
        else if (!res->up())
            continue;

        res->frame(event.ms);
    }
}

void LTabletTool::sendButtonEvent(const CZTabletToolButtonEvent &event) noexcept
{
    for (auto *res : m_resources)
    {
        if (!res->entered() || event.pressed == res->isPressed(event.button))
            continue;

        res->button(event);
        res->frame(event.ms);
    }
}

std::shared_ptr<LCursorSource> LTabletTool::cursorSource() const noexcept
{
    for (const auto *res : m_resources)
        if (res->entered() && res->cursor())
            return res->cursor();

    return {};
}

void LTabletTool::moveCursor() noexcept
{
    cursor()->setPos(m_globalPos);
    cursor()->repaintOutputs(true);

    // Kept within the outputs
    if (isRelative())
        m_globalPos = cursor()->pos();

    if (m_focus)
    {
        const auto source { cursorSource() };
        cursor()->setSource(source);

        if (!source)
            cursor()->setVisible(true);
    }
}

void LTabletTool::continueAsPointer() noexcept
{
    setFocus(nullptr);

    if (!m_down)
        return;

    // Released as any other by sendPointerButton()
    seat()->pointer()->setDraggingSurface(nullptr);
    seat()->pointer()->setFocus(nullptr);
    seat()->pointer()->pressedButtons.insert(BTN_LEFT);
    m_pointerButtons.insert(BTN_LEFT);
}

void LTabletTool::sendPointerMove(const CZInputEvent &event, bool force) noexcept
{
    auto e { MakePointerEvent<CZPointerMoveEvent>(event) };
    const LSurface *focus { seat()->pointer()->focus() };

    // The cursor doesn't move while locked: the distance to it would be sent again with each event
    if (focus && focus->pointerConstraintEnabled() && focus->pointerConstraintMode() == LSurface::Lock)
        e.delta = m_globalDelta;
    else
        e.delta = m_globalPos - cursor()->pos();

    if (!force && e.delta.isZero())
        return;

    e.deltaUnaccelerated = e.delta;
    CZCore::Get()->sendEvent(e, *seat()->pointer());
}

void LTabletTool::sendPointerButton(const CZInputEvent &event, UInt32 button, bool pressed) noexcept
{
    if (pressed ? !m_pointerButtons.insert(button).second : m_pointerButtons.erase(button) == 0)
        return;

    auto e { MakePointerEvent<CZPointerButtonEvent>(event) };
    e.button = button;
    e.pressed = pressed;
    CZCore::Get()->sendEvent(e, *seat()->pointer());
}

void LTabletTool::sendPointerScroll(const CZInputEvent &event) noexcept
{
    if (!event.pen || !event.pen->changedAxes.has(CZTabletToolSample::Wheel) || event.pen->wheelDegrees == 0.f)
        return;

    auto e { MakePointerEvent<CZPointerScrollEvent>(event) };
    e.hasY = true;
    e.axes.fY = event.pen->wheelDegrees;

    // Like the wheel of a mouse: clients get one or the other, depending on their version of wl_seat
    e.source = CZPointerScrollEvent::Wheel;
    e.axesDiscrete.fY = event.pen->wheelClicks * 120;
    CZCore::Get()->sendEvent(e, *seat()->pointer());

    e.serial = CZTime::NextSerial();
    e.source = CZPointerScrollEvent::WheelLegacy;
    e.axesDiscrete.fY = event.pen->wheelClicks;
    CZCore::Get()->sendEvent(e, *seat()->pointer());
}

void LTabletTool::releasePointerButtons(const CZInputEvent &event) noexcept
{
    while (!m_pointerButtons.empty())
        sendPointerButton(event, *m_pointerButtons.begin(), false);
}

UInt32 LTabletTool::PointerButton(UInt32 toolButton) noexcept
{
    return CZTabletToolButtonEvent::PointerButton(toolButton);
}
