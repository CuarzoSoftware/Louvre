#include <CZ/Louvre/Protocols/Tablet/RTabletSeat.h>
#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LTabletTool.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/Seat/LPointer.h>
#include <CZ/Louvre/Seat/LDND.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Core/CZTabletToolSample.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTime.h>
#include <CZ/Core/Events/CZTabletPadButtonEvent.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>
#include <CZ/Core/Events/CZTabletPadModeEvent.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <CZ/Core/Events/CZTabletToolButtonEvent.h>
#include <CZ/Core/Events/CZTabletToolMoveEvent.h>
#include <CZ/Core/Events/CZTabletToolProximityEvent.h>
#include <CZ/Core/Events/CZTabletToolTipEvent.h>
#include <algorithm>
#include <cassert>

using namespace CZ;

LTablet::LTablet(const void *params) noexcept : LFactoryObject(FactoryObjectType)
{
    assert(params != nullptr && "Invalid parameter passed to LTablet constructor.");
    LTablet **ptr { (LTablet**) params };
    assert(*ptr == nullptr && *ptr == seat()->tablet() && "Only a single LTablet instance can exist.");
    *ptr = this;
}

LTablet::~LTablet() noexcept
{
    notifyDestruction();

    for (LTabletTool *tool : m_tools)
        delete tool;

    for (LTabletPad *pad : m_pads)
        delete pad;
}

LTabletTool *LTablet::findTool(const CZTabletTool *tool) const noexcept
{
    for (LTabletTool *t : m_tools)
        if (t->tool().get() == tool)
            return t;

    return nullptr;
}

LTabletTool *LTablet::findTool(const CZEvent &event) const noexcept
{
    if (!event.isTabletEvent())
        return nullptr;

    const auto &pen { static_cast<const CZInputEvent&>(event).pen };
    return pen ? findTool(pen->tool.get()) : nullptr;
}

LTabletPad *LTablet::findPad(const CZInputDevice *device) const noexcept
{
    for (LTabletPad *pad : m_pads)
        if (pad->device().get() == device)
            return pad;

    return nullptr;
}

bool LTablet::clientHasTool(const CZEvent &event, const LClient *client) const noexcept
{
    if (const LTabletTool *tool { findTool(event) }; tool && tool->focus())
        return tool->focus()->client() == client;

    return seat()->keyboard()->focus() && seat()->keyboard()->focus()->client() == client;
}

void LTablet::updateToolFocus(LTabletTool &tool) noexcept
{
    if (tool.isHeld())
        return;

    LSurface *surface { tool.inProximity() ? seat()->surfaceAt(SkIPoint::Make(
        SkScalarFloorToInt(tool.globalPos().x()), SkScalarFloorToInt(tool.globalPos().y()))) : nullptr };

    if (surface && (!tool.isSupportedBy(surface->client()) || emulatesPointer(tool, surface)))
        surface = nullptr;

    // There's a single cursor: only one of them is over the surface
    if (surface)
        seat()->pointer()->setFocus(nullptr);

    tool.setFocus(surface);
}

void LTablet::clearFocus(const LSurface *surface) noexcept
{
    for (LTabletTool *tool : m_tools)
        if (!surface || tool->focus() == surface)
            tool->setFocus(nullptr);
}

void LTablet::cancel() noexcept
{
    for (LTabletTool *tool : m_tools)
        leaveProximity(*tool);

    for (LTabletPad *pad : m_pads)
        releasePad(*pad);
}

void LTablet::devicePlugged(const std::shared_ptr<CZInputDevice> &device) noexcept
{
    if (device->caps.has(CZInputDevice::TabletTool) && std::find(m_devices.begin(), m_devices.end(), device) == m_devices.end())
    {
        m_devices.emplace_back(device);

        for (auto *seatRes : m_seatRes)
            seatRes->tabletAdded(device);

        pairPads();
    }

    if (device->caps.has(CZInputDevice::TabletPad) && device->padInfo && !findPad(device.get()))
    {
        auto *pad { new LTabletPad(device) };
        m_pads.emplace_back(pad);
        pairPads();

        for (auto *seatRes : m_seatRes)
            seatRes->padAdded(pad);

        keyboardFocusChanged();
    }
}

void LTablet::pairPads() noexcept
{
    for (LTabletPad *pad : m_pads)
    {
        std::shared_ptr<CZInputDevice> tablet;

        for (const auto &device : m_devices)
        {
            if (pad->device()->groupId != 0 && device->groupId == pad->device()->groupId)
            {
                tablet = device;
                break;
            }
        }

        // Clients need one, also those of remotes
        if (!tablet && !m_devices.empty())
            tablet = m_devices.front();

        pad->setTablet(tablet);
    }
}

void LTablet::deviceUnplugged(const std::shared_ptr<CZInputDevice> &device) noexcept
{
    for (size_t i = 0; i < m_tools.size();)
    {
        LTabletTool *tool { m_tools[i] };

        if (tool->device() == device)
        {
            leaveProximity(*tool);

            // Can't be told apart from others: it never comes back
            if (tool->tool()->serial == 0)
            {
                m_tools.erase(m_tools.begin() + i);
                delete tool;
                continue;
            }
        }

        i++;
    }

    if (LTabletPad *pad { findPad(device.get()) })
    {
        releasePad(*pad);
        std::erase(m_pads, pad);
        delete pad;
    }

    const auto it { std::find(m_devices.begin(), m_devices.end(), device) };

    if (it == m_devices.end())
        return;

    m_devices.erase(it);
    pairPads(); // They leave before it's removed

    for (auto *tabletRes : m_tabletRes)
        if (tabletRes->device() == device)
            tabletRes->removed();
}

void LTablet::leaveProximity(LTabletTool &tool) noexcept
{
    if (!tool.inProximity())
        return;

    // The user didn't lift the tip: what's being dragged with it isn't dropped
    if (seat()->dnd()->dragging() && findTool(seat()->dnd()->triggeringEvent()) == &tool)
        seat()->dnd()->cancel();

    auto sample { std::make_shared<CZTabletToolSample>(*tool.m_sample) };
    sample->changedAxes.set(0);
    sample->tipDown = false;
    sample->pressure = 0.f;
    sample->delta = { 0.f, 0.f };
    sample->wheelDegrees = 0.f;
    sample->wheelClicks = 0;

    if (tool.isDown())
    {
        CZTabletToolTipEvent e {};
        e.device = tool.device();
        e.pen = sample;
        toolEvent(e);
    }

    while (!tool.pressedButtons().empty())
    {
        CZTabletToolButtonEvent e {};
        e.device = tool.device();
        e.pen = sample;
        e.button = *tool.pressedButtons().begin();
        toolEvent(e);
    }

    CZTabletToolProximityEvent e {};
    e.device = tool.device();
    e.pen = sample;
    toolEvent(e);
}

void LTablet::toolEvent(const CZInputEvent &event) noexcept
{
    if (!event.pen || !event.pen->tool || !event.device)
        return;

    LTabletTool *tool { findTool(event.pen->tool.get()) };
    const bool proximityIn { event.type() == CZEvent::Type::TabletToolProximity &&
        static_cast<const CZTabletToolProximityEvent&>(event).in };

    if (proximityIn)
    {
        // Clients know the tablet before the tools used on it
        devicePlugged(event.device);

        if (!tool)
        {
            m_tools.emplace_back(tool = new LTabletTool(event.pen->tool));

            for (auto *seatRes : m_seatRes)
                seatRes->toolAdded(tool);
        }
        else
            leaveProximity(*tool); // From another tablet, usually it did already

        tool->m_device = event.device;
        tool->m_output.reset(outputFor(*event.device));
        tool->m_inProximity = true;
    }
    // Moved away by cancel() or deviceUnplugged()
    else if (!tool || !tool->inProximity())
        return;

    tool->m_sample = event.pen;
    tool->m_ms = event.ms;

    if (proximityIn || event.type() == CZEvent::Type::TabletToolMove)
    {
        const SkPoint prev { proximityIn ? cursor()->pos() : tool->m_globalPos };

        // Its output is gone
        if (!tool->output())
            tool->m_output.reset(outputFor(*event.device));

        if (!tool->isRelative())
            tool->m_globalPos = toGlobal(*tool, event.pen->tabletPos);
        else
            tool->m_globalPos = proximityIn ? cursor()->pos() : cursor()->pos() + event.pen->delta;

        tool->m_globalDelta = tool->isRelative() && !proximityIn ? event.pen->delta : tool->m_globalPos - prev;
    }

    switch (event.type())
    {
    case CZEvent::Type::TabletToolProximity:
    {
        if (!proximityIn)
            tool->m_inProximity = false;

        toolProximityEvent(*tool, static_cast<const CZTabletToolProximityEvent&>(event));
        break;
    }
    case CZEvent::Type::TabletToolMove:
    {
        const auto &e { static_cast<const CZTabletToolMoveEvent&>(event) };
        e.pos = tool->globalPos();
        toolMoveEvent(*tool, e);
        break;
    }
    case CZEvent::Type::TabletToolTip:
    {
        const auto &e { static_cast<const CZTabletToolTipEvent&>(event) };

        if (tool->m_down == e.down)
            return;

        tool->m_down = e.down;
        toolTipEvent(*tool, e);
        break;
    }
    case CZEvent::Type::TabletToolButton:
    {
        const auto &e { static_cast<const CZTabletToolButtonEvent&>(event) };

        if (e.pressed ? !tool->m_pressedButtons.insert(e.button).second : tool->m_pressedButtons.erase(e.button) == 0)
            return;

        toolButtonEvent(*tool, e);
        break;
    }
    default:
        break;
    }
}

void LTablet::releasePad(LTabletPad &pad) noexcept
{
    const auto release = [this, &pad](auto &&e)
    {
        const auto &groups { pad.info().groups };

        // The group each control is in
        const auto has = [&e](const CZTabletPadInfo::Group &group)
        {
            if constexpr (requires { e.button; })
                return std::find(group.buttons.begin(), group.buttons.end(), e.button) != group.buttons.end();
            else if constexpr (requires { e.ring; })
                return std::find(group.rings.begin(), group.rings.end(), e.ring) != group.rings.end();
            else
                return std::find(group.strips.begin(), group.strips.end(), e.strip) != group.strips.end();
        };

        const auto it { std::find_if(groups.begin(), groups.end(), has) };
        e.device = pad.device();
        e.ms = CZTime::Ms();
        e.us = CZTime::Us();
        e.group = it == groups.end() ? 0 : UInt32(it - groups.begin());
        e.mode = pad.mode(e.group);
        padEvent(e);
    };

    while (!pad.m_pressedButtons.empty())
    {
        CZTabletPadButtonEvent e {};
        e.button = *pad.m_pressedButtons.begin();
        release(e);
    }

    while (!pad.m_touchedRings.empty())
    {
        CZTabletPadRingEvent e {};
        e.ring = *pad.m_touchedRings.begin();
        e.source = CZTabletPadEvent::Finger;
        e.stopped = true;
        release(e);
    }

    while (!pad.m_touchedStrips.empty())
    {
        CZTabletPadStripEvent e {};
        e.strip = *pad.m_touchedStrips.begin();
        e.source = CZTabletPadEvent::Finger;
        e.stopped = true;
        release(e);
    }
}

void LTablet::padEvent(const CZTabletPadEvent &event) noexcept
{
    LTabletPad *pad { findPad(event.device.get()) };

    if (!pad)
        return;

    // Returns false for releases of what isn't touched, e.g. after cancel()
    const auto touch = [](std::unordered_set<UInt32> &touched, UInt32 index, const auto &e)
    {
        if (e.stopped)
            return touched.erase(index) != 0;

        if (e.source == CZTabletPadEvent::Finger)
            touched.insert(index);

        return true;
    };

    switch (event.type())
    {
    case CZEvent::Type::TabletPadButton:
    {
        const auto &e { static_cast<const CZTabletPadButtonEvent&>(event) };

        if (e.pressed ? pad->m_pressedButtons.insert(e.button).second : pad->m_pressedButtons.erase(e.button) != 0)
            padButtonEvent(*pad, e);
        break;
    }
    case CZEvent::Type::TabletPadRing:
    {
        const auto &e { static_cast<const CZTabletPadRingEvent&>(event) };

        if (touch(pad->m_touchedRings, e.ring, e))
            padRingEvent(*pad, e);
        break;
    }
    case CZEvent::Type::TabletPadStrip:
    {
        const auto &e { static_cast<const CZTabletPadStripEvent&>(event) };

        if (touch(pad->m_touchedStrips, e.strip, e))
            padStripEvent(*pad, e);
        break;
    }
    case CZEvent::Type::TabletPadDial:
        padDialEvent(*pad, static_cast<const CZTabletPadDialEvent&>(event));
        break;
    case CZEvent::Type::TabletPadMode:
    {
        if (event.group >= pad->m_modes.size() || pad->m_modes[event.group] == event.mode)
            break;

        pad->m_modes[event.group] = event.mode;
        padModeEvent(*pad, static_cast<const CZTabletPadModeEvent&>(event));
        break;
    }
    default:
        break;
    }
}

bool LTablet::event(const CZEvent &e) noexcept
{
    if (e.typeIsAnyOf(CZEvent::Type::TabletToolProximity, CZEvent::Type::TabletToolMove,
                      CZEvent::Type::TabletToolTip, CZEvent::Type::TabletToolButton))
    {
        const auto &event { static_cast<const CZInputEvent&>(e) };
        const Float32 pressure { event.pen && event.pen->tool ? pressureFor(*event.pen->tool, event.pen->pressure) : 0.f };

        if (event.pen && event.pen->tool && pressure != event.pen->pressure)
        {
            // Neither the event nor its sample are modified: others may have them
            const auto copy { std::static_pointer_cast<CZInputEvent>(e.copy()) };
            auto sample { std::make_shared<CZTabletToolSample>(*event.pen) };
            sample->pressure = pressure;
            copy->pen = std::move(sample);
            toolEvent(*copy);
        }
        else
            toolEvent(event);
    }
    else if (e.typeIsAnyOf(CZEvent::Type::TabletPadButton, CZEvent::Type::TabletPadRing, CZEvent::Type::TabletPadStrip,
                           CZEvent::Type::TabletPadDial, CZEvent::Type::TabletPadMode))
        padEvent(static_cast<const CZTabletPadEvent&>(e));

    return LFactoryObject::event(e);
}
