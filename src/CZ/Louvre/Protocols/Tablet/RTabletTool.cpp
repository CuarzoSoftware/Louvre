#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletSeat.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletTool.h>
#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/Roles/LCursorRole.h>
#include <CZ/Louvre/Cursor/LRoleCursorSource.h>
#include <CZ/Louvre/Seat/LTabletTool.h>
#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/CZTime.h>
#include <CZ/Core/Utils/CZVectorUtils.h>
#include <algorithm>
#include <cmath>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

using Axis = CZTabletToolSample::Axis;

static const struct zwp_tablet_tool_v2_interface imp
{
    .set_cursor = &RTabletTool::set_cursor,
    .destroy = &RTabletTool::destroy
};

// The protocol's range for [0, 1] and [-1, 1]
static Int32 Normalized(Float32 value, Float32 min) noexcept
{
    return Int32(std::lround(std::clamp(value, min, 1.f) * 65535.f));
}

RTabletTool::RTabletTool(RTabletSeat *seat, LTabletTool *tool) noexcept :
    LResource(
        seat->client(),
        &zwp_tablet_tool_v2_interface,
        seat->version(),
        0,
        &imp),
    m_tool(tool),
    m_seatId(seat->seatId())
{
    tool->m_resources.emplace_back(this);
}

RTabletTool::~RTabletTool() noexcept
{
    if (m_tool)
        CZVectorUtils::RemoveOneUnordered(m_tool->m_resources, this);
}

RTablet *RTabletTool::findTablet(const CZInputDevice *device) const noexcept
{
    return RTablet::Find(seatId(), device);
}

void RTabletTool::setCursor(std::shared_ptr<LCursorSource> source) noexcept
{
    m_cursor = source;

    if (m_tool && seat()->tablet())
        seat()->tablet()->setCursorRequest(*m_tool, source);
}

/******************** REQUESTS ********************/

void RTabletTool::set_cursor(wl_client */*client*/, wl_resource *resource, UInt32 serial, wl_resource *surface, Int32 hotspot_x, Int32 hotspot_y)
{
    auto &res { *static_cast<RTabletTool*>(wl_resource_get_user_data(resource)) };

    if (!res.entered() || res.enterSerial() != serial)
    {
        LLog(CZTrace, CZLN, "Set cursor request without a valid proximity_in event serial. Ignoring it...");
        return;
    }

    const auto &enter { res.client()->eventHistory().tablet.enter };

    if (auto source { LCursorRole::MakeSource(res, ZWP_TABLET_TOOL_V2_ERROR_ROLE, surface, { hotspot_x, hotspot_y }, enter.copy()) })
        res.setCursor(source);
}

void RTabletTool::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletTool::describe() noexcept
{
    const CZTabletTool &info { *m_tool->tool() };

    zwp_tablet_tool_v2_send_type(resource(), info.type);

    if (info.serial != 0)
        zwp_tablet_tool_v2_send_hardware_serial(resource(), UInt32(info.serial >> 32), UInt32(info.serial));

    if (info.hardwareId != 0)
        zwp_tablet_tool_v2_send_hardware_id_wacom(resource(), UInt32(info.hardwareId >> 32), UInt32(info.hardwareId));

    static constexpr std::pair<CZTabletTool::Capability, UInt32> caps[]
    {
        { CZTabletTool::Tilt,     ZWP_TABLET_TOOL_V2_CAPABILITY_TILT },
        { CZTabletTool::Pressure, ZWP_TABLET_TOOL_V2_CAPABILITY_PRESSURE },
        { CZTabletTool::Distance, ZWP_TABLET_TOOL_V2_CAPABILITY_DISTANCE },
        { CZTabletTool::Rotation, ZWP_TABLET_TOOL_V2_CAPABILITY_ROTATION },
        { CZTabletTool::Slider,   ZWP_TABLET_TOOL_V2_CAPABILITY_SLIDER },
        { CZTabletTool::Wheel,    ZWP_TABLET_TOOL_V2_CAPABILITY_WHEEL }
    };

    for (const auto &[cap, wlCap] : caps)
        if (info.caps.has(cap))
            zwp_tablet_tool_v2_send_capability(resource(), wlCap);

    zwp_tablet_tool_v2_send_done(resource());
}

void RTabletTool::removed() noexcept
{
    proximityOut(CZTime::Ms());
    m_tool.reset();
    m_cursor.reset();
    zwp_tablet_tool_v2_send_removed(resource());
}

void RTabletTool::proximityIn(const CZTabletToolEnterEvent &event, RTablet *tablet, Wayland::RWlSurface *surface) noexcept
{
    auto &clientEvent { client()->imp()->eventHistory.tablet.enter };

    if (clientEvent.serial != event.serial)
        clientEvent = event;

    m_entered = true;
    m_enterSerial = event.serial;
    zwp_tablet_tool_v2_send_proximity_in(resource(), event.serial, tablet->resource(), surface->resource());
}

void RTabletTool::proximityOut(UInt32 ms) noexcept
{
    if (!m_entered)
        return;

    while (!m_buttons.empty())
    {
        CZTabletToolButtonEvent e {};
        e.ms = ms;
        e.button = *m_buttons.begin();
        e.pressed = false;
        button(e);
    }

    up();
    m_entered = false;
    zwp_tablet_tool_v2_send_proximity_out(resource());
    frame(ms);
}

void RTabletTool::down(const CZTabletToolTipEvent &event) noexcept
{
    auto &clientEvent { client()->imp()->eventHistory.tablet.down };

    if (clientEvent.serial != event.serial)
        clientEvent = event;

    m_down = true;
    zwp_tablet_tool_v2_send_down(resource(), event.serial);
}

bool RTabletTool::up() noexcept
{
    if (!m_down)
        return false;

    m_down = false;
    zwp_tablet_tool_v2_send_up(resource());
    return true;
}

void RTabletTool::button(const CZTabletToolButtonEvent &event) noexcept
{
    auto &history { client()->imp()->eventHistory.tablet };

    if (history.button[history.buttonIndex].serial != event.serial)
    {
        history.buttonIndex = (history.buttonIndex + 1) % std::size(history.button);
        history.button[history.buttonIndex] = event;
    }

    if (event.pressed)
        m_buttons.insert(event.button);
    else
        m_buttons.erase(event.button);

    zwp_tablet_tool_v2_send_button(resource(), event.serial, event.button,
        event.pressed ? ZWP_TABLET_TOOL_V2_BUTTON_STATE_PRESSED : ZWP_TABLET_TOOL_V2_BUTTON_STATE_RELEASED);
}

bool RTabletTool::axes(const CZTabletToolSample &sample, CZBitset<Axis> which, SkPoint pos) noexcept
{
    const auto caps { sample.tool->caps };
    bool sent { false };

    if (which.has(Axis::Position))
    {
        zwp_tablet_tool_v2_send_motion(resource(), wl_fixed_from_double(pos.x()), wl_fixed_from_double(pos.y()));
        sent = true;
    }

    if (which.has(Axis::Pressure) && caps.has(CZTabletTool::Pressure))
    {
        zwp_tablet_tool_v2_send_pressure(resource(), Normalized(sample.pressure, 0.f));
        sent = true;
    }

    if (which.has(Axis::Distance) && caps.has(CZTabletTool::Distance))
    {
        zwp_tablet_tool_v2_send_distance(resource(), Normalized(sample.distance, 0.f));
        sent = true;
    }

    if (which.has(Axis::Tilt) && caps.has(CZTabletTool::Tilt))
    {
        zwp_tablet_tool_v2_send_tilt(resource(), wl_fixed_from_double(sample.tilt.x()), wl_fixed_from_double(sample.tilt.y()));
        sent = true;
    }

    if (which.has(Axis::Rotation) && caps.has(CZTabletTool::Rotation))
    {
        zwp_tablet_tool_v2_send_rotation(resource(), wl_fixed_from_double(sample.rotation));
        sent = true;
    }

    if (which.has(Axis::Slider) && caps.has(CZTabletTool::Slider))
    {
        zwp_tablet_tool_v2_send_slider(resource(), Normalized(sample.slider, -1.f));
        sent = true;
    }

    if (which.has(Axis::Wheel) && caps.has(CZTabletTool::Wheel) && (sample.wheelDegrees != 0.f || sample.wheelClicks != 0))
    {
        zwp_tablet_tool_v2_send_wheel(resource(), wl_fixed_from_double(sample.wheelDegrees), sample.wheelClicks);
        sent = true;
    }

    return sent;
}

void RTabletTool::frame(UInt32 ms) noexcept
{
    zwp_tablet_tool_v2_send_frame(resource(), ms);
}
