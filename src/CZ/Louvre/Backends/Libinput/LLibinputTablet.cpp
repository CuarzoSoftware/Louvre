#include <CZ/Louvre/Backends/Libinput/LLibinputTablet.h>
#include <CZ/Core/CZCore.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTabletToolSample.h>
#include <CZ/Core/Events/CZTabletToolButtonEvent.h>
#include <CZ/Core/Events/CZTabletToolMoveEvent.h>
#include <CZ/Core/Events/CZTabletToolProximityEvent.h>
#include <CZ/Core/Events/CZTabletToolTipEvent.h>
#include <CZ/Core/Events/CZTabletPadButtonEvent.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>
#include <CZ/Core/Events/CZTabletPadModeEvent.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <cmath>

using namespace CZ;

static CZTabletTool::Type ToolType(libinput_tablet_tool *tool) noexcept
{
    switch (libinput_tablet_tool_get_type(tool))
    {
    case LIBINPUT_TABLET_TOOL_TYPE_ERASER:
        return CZTabletTool::Eraser;
    case LIBINPUT_TABLET_TOOL_TYPE_BRUSH:
        return CZTabletTool::Brush;
    case LIBINPUT_TABLET_TOOL_TYPE_PENCIL:
        return CZTabletTool::Pencil;
    case LIBINPUT_TABLET_TOOL_TYPE_AIRBRUSH:
        return CZTabletTool::Airbrush;
    case LIBINPUT_TABLET_TOOL_TYPE_MOUSE:
        return CZTabletTool::Mouse;
    case LIBINPUT_TABLET_TOOL_TYPE_LENS:
        return CZTabletTool::Lens;
    default:
        return CZTabletTool::Pen;
    }
}

static CZBitset<CZTabletTool::Capability> ToolCapabilities(libinput_tablet_tool *tool) noexcept
{
    CZBitset<CZTabletTool::Capability> caps;
    caps.setFlag(CZTabletTool::Tilt, libinput_tablet_tool_has_tilt(tool));
    caps.setFlag(CZTabletTool::Pressure, libinput_tablet_tool_has_pressure(tool));
    caps.setFlag(CZTabletTool::Distance, libinput_tablet_tool_has_distance(tool));
    caps.setFlag(CZTabletTool::Rotation, libinput_tablet_tool_has_rotation(tool));
    caps.setFlag(CZTabletTool::Slider, libinput_tablet_tool_has_slider(tool));
    caps.setFlag(CZTabletTool::Wheel, libinput_tablet_tool_has_wheel(tool));
    return caps;
}

std::shared_ptr<const CZTabletPadInfo> LLibinputTablet::PadInfo(libinput_device *dev) noexcept
{
    if (!libinput_device_has_capability(dev, LIBINPUT_DEVICE_CAP_TABLET_PAD))
        return {};

    // They return -1 on error
    const auto count = [](int n) { return n > 0 ? UInt32(n) : 0; };

    auto info { std::make_shared<CZTabletPadInfo>() };
    info->buttonCount = count(libinput_device_tablet_pad_get_num_buttons(dev));
    const UInt32 rings { count(libinput_device_tablet_pad_get_num_rings(dev)) };
    const UInt32 strips { count(libinput_device_tablet_pad_get_num_strips(dev)) };
#ifdef LOUVRE_LIBINPUT_1_26
    const UInt32 dials { count(libinput_device_tablet_pad_get_num_dials(dev)) };
#endif

    for (UInt32 g = 0; g < count(libinput_device_tablet_pad_get_num_mode_groups(dev)); g++)
    {
        auto *native { libinput_device_tablet_pad_get_mode_group(dev, g) };
        auto &group { info->groups.emplace_back() };
        group.modes = libinput_tablet_pad_mode_group_get_num_modes(native);

        for (UInt32 i = 0; i < info->buttonCount; i++)
            if (libinput_tablet_pad_mode_group_has_button(native, i))
                group.buttons.emplace_back(i);

        for (UInt32 i = 0; i < rings; i++)
            if (libinput_tablet_pad_mode_group_has_ring(native, i))
                group.rings.emplace_back(i);

        for (UInt32 i = 0; i < strips; i++)
            if (libinput_tablet_pad_mode_group_has_strip(native, i))
                group.strips.emplace_back(i);

#ifdef LOUVRE_LIBINPUT_1_26
        for (UInt32 i = 0; i < dials; i++)
            if (libinput_tablet_pad_mode_group_has_dial(native, i))
                group.dials.emplace_back(i);
#endif
    }

    return info;
}

bool LLibinputTablet::dispatch(libinput_event *ev, const std::shared_ptr<CZInputDevice> &device, CZObject &target) noexcept
{
    switch (libinput_event_get_type(ev))
    {
    case LIBINPUT_EVENT_TABLET_TOOL_PROXIMITY:
    case LIBINPUT_EVENT_TABLET_TOOL_AXIS:
    case LIBINPUT_EVENT_TABLET_TOOL_TIP:
    case LIBINPUT_EVENT_TABLET_TOOL_BUTTON:
        dispatchTool(ev, device, target);
        return true;
    case LIBINPUT_EVENT_TABLET_PAD_BUTTON:
    case LIBINPUT_EVENT_TABLET_PAD_RING:
    case LIBINPUT_EVENT_TABLET_PAD_STRIP:
#ifdef LOUVRE_LIBINPUT_1_26
    case LIBINPUT_EVENT_TABLET_PAD_DIAL:
#endif
        dispatchPad(ev, device, target);
        return true;
    default:
        return false;
    }
}

const std::shared_ptr<CZTabletTool> &LLibinputTablet::getTool(libinput_tablet_tool *native, const CZInputDevice *device) noexcept
{
    if (auto it { m_tools.find(native) }; it != m_tools.end())
        return it->second.tool;

    const bool unique { libinput_tablet_tool_is_unique(native) != 0 };
    CZTabletTool::NativeHandle handle {};
    handle.libinput = libinput_tablet_tool_ref(native);

    return m_tools.emplace(native, Tool {
        CZTabletTool::Make(
            ToolType(native),
            ToolCapabilities(native),
            unique ? libinput_tablet_tool_get_serial(native) : 0,
            libinput_tablet_tool_get_tool_id(native),
            CZTabletTool::NativeHandleType::Libinput,
            handle),
        unique ? nullptr : device }).first->second.tool;
}

void LLibinputTablet::forget(libinput_tablet_tool *native, Tool &tool) noexcept
{
    // Others may still have it
    tool.tool->nativeHandle = {};
    tool.tool->nativeHandleType = CZTabletTool::NativeHandleType::None;
    libinput_tablet_tool_unref(native);
}

void LLibinputTablet::deviceRemoved(const CZInputDevice *device) noexcept
{
    m_padModes.erase(device);

    for (auto it = m_tools.begin(); it != m_tools.end();)
    {
        if (it->second.device == device)
        {
            forget(it->first, it->second);
            it = m_tools.erase(it);
        }
        else
            it++;
    }
}

void LLibinputTablet::clear() noexcept
{
    for (auto &[native, tool] : m_tools)
        forget(native, tool);

    m_tools.clear();
    m_padModes.clear();
}

void LLibinputTablet::dispatchTool(libinput_event *ev, const std::shared_ptr<CZInputDevice> &device, CZObject &target) noexcept
{
    auto *native { libinput_event_get_tablet_tool_event(ev) };
    const auto type { libinput_event_get_type(ev) };
    auto sample { std::make_shared<CZTabletToolSample>() };
    auto &s { *sample };

    s.tool = getTool(libinput_event_tablet_tool_get_tool(native), device.get());
    s.changedAxes.setFlag(CZTabletToolSample::Position, libinput_event_tablet_tool_x_has_changed(native) || libinput_event_tablet_tool_y_has_changed(native));
    s.changedAxes.setFlag(CZTabletToolSample::Pressure, libinput_event_tablet_tool_pressure_has_changed(native));
    s.changedAxes.setFlag(CZTabletToolSample::Distance, libinput_event_tablet_tool_distance_has_changed(native));
    s.changedAxes.setFlag(CZTabletToolSample::Tilt, libinput_event_tablet_tool_tilt_x_has_changed(native) || libinput_event_tablet_tool_tilt_y_has_changed(native));
    s.changedAxes.setFlag(CZTabletToolSample::Rotation, libinput_event_tablet_tool_rotation_has_changed(native));
    s.changedAxes.setFlag(CZTabletToolSample::Slider, libinput_event_tablet_tool_slider_has_changed(native));
    s.changedAxes.setFlag(CZTabletToolSample::Wheel, libinput_event_tablet_tool_wheel_has_changed(native));
    s.tipDown = libinput_event_tablet_tool_get_tip_state(native) == LIBINPUT_TABLET_TOOL_TIP_DOWN;
    s.tabletPos.set(libinput_event_tablet_tool_get_x_transformed(native, 1), libinput_event_tablet_tool_get_y_transformed(native, 1));
    s.delta.set(libinput_event_tablet_tool_get_dx(native), libinput_event_tablet_tool_get_dy(native));
    s.pressure = libinput_event_tablet_tool_get_pressure(native);
    s.distance = libinput_event_tablet_tool_get_distance(native);
    s.tilt.set(libinput_event_tablet_tool_get_tilt_x(native), libinput_event_tablet_tool_get_tilt_y(native));
    s.rotation = libinput_event_tablet_tool_get_rotation(native);
    s.slider = libinput_event_tablet_tool_get_slider_position(native);
    s.wheelDegrees = libinput_event_tablet_tool_get_wheel_delta(native);
    s.wheelClicks = libinput_event_tablet_tool_get_wheel_delta_discrete(native);

    const auto send = [&](auto &&e)
    {
        e.ms = libinput_event_tablet_tool_get_time(native);
        e.us = libinput_event_tablet_tool_get_time_usec(native);
        e.device = device;
        e.pen = sample;
        CZCore::Get()->sendEvent(e, target);
    };

    if (type == LIBINPUT_EVENT_TABLET_TOOL_PROXIMITY)
    {
        CZTabletToolProximityEvent e {};
        e.in = libinput_event_tablet_tool_get_proximity_state(native) == LIBINPUT_TABLET_TOOL_PROXIMITY_STATE_IN;
        send(e);
        return;
    }

    if (type == LIBINPUT_EVENT_TABLET_TOOL_AXIS)
    {
        send(CZTabletToolMoveEvent());
        return;
    }

    // Tip and button events may also have moved it: moved first, so it's pressed or released where it is now
    if (!s.changedAxes.isEmpty())
    {
        if (type == LIBINPUT_EVENT_TABLET_TOOL_TIP)
            s.tipDown = !s.tipDown; // Not yet

        send(CZTabletToolMoveEvent());

        // The one sent isn't modified: receivers may keep it
        sample = std::make_shared<CZTabletToolSample>(s);
        sample->changedAxes.set(0);
        sample->delta.set(0.f, 0.f);
        sample->wheelDegrees = 0.f;
        sample->wheelClicks = 0;

        if (type == LIBINPUT_EVENT_TABLET_TOOL_TIP)
            sample->tipDown = !sample->tipDown;
    }

    if (type == LIBINPUT_EVENT_TABLET_TOOL_TIP)
    {
        CZTabletToolTipEvent e {};
        e.down = sample->tipDown;
        send(e);
    }
    else
    {
        CZTabletToolButtonEvent e {};
        e.button = libinput_event_tablet_tool_get_button(native);
        e.pressed = libinput_event_tablet_tool_get_button_state(native) == LIBINPUT_BUTTON_STATE_PRESSED;
        send(e);
    }
}

void LLibinputTablet::dispatchPad(libinput_event *ev, const std::shared_ptr<CZInputDevice> &device, CZObject &target) noexcept
{
    auto *native { libinput_event_get_tablet_pad_event(ev) };
    const UInt32 group { libinput_tablet_pad_mode_group_get_index(libinput_event_tablet_pad_get_mode_group(native)) };
    const UInt32 mode { libinput_event_tablet_pad_get_mode(native) };

    const auto send = [&](auto &&e)
    {
        e.ms = libinput_event_tablet_pad_get_time(native);
        e.us = libinput_event_tablet_pad_get_time_usec(native);
        e.device = device;
        e.group = group;
        e.mode = mode;
        CZCore::Get()->sendEvent(e, target);
    };

    // Switched by this event (e.g. a button for it): the new mode is the one it has
    auto &modes { m_padModes[device.get()] };

    if (modes.size() <= group)
        modes.resize(group + 1, 0);

    if (modes[group] != mode)
    {
        modes[group] = mode;
        send(CZTabletPadModeEvent());
    }

    switch (libinput_event_get_type(ev))
    {
    case LIBINPUT_EVENT_TABLET_PAD_BUTTON:
    {
        CZTabletPadButtonEvent e {};
        e.button = libinput_event_tablet_pad_get_button_number(native);
        e.pressed = libinput_event_tablet_pad_get_button_state(native) == LIBINPUT_BUTTON_STATE_PRESSED;
        send(e);
        break;
    }
    case LIBINPUT_EVENT_TABLET_PAD_RING:
    {
        CZTabletPadRingEvent e {};
        e.ring = libinput_event_tablet_pad_get_ring_number(native);
        e.source = libinput_event_tablet_pad_get_ring_source(native) == LIBINPUT_TABLET_PAD_RING_SOURCE_FINGER ?
            CZTabletPadEvent::Finger : CZTabletPadEvent::Unknown;
        const double degrees { libinput_event_tablet_pad_get_ring_position(native) };
        e.stopped = degrees < 0.; // -1
        e.degrees = e.stopped ? 0.f : degrees;
        send(e);
        break;
    }
    case LIBINPUT_EVENT_TABLET_PAD_STRIP:
    {
        CZTabletPadStripEvent e {};
        e.strip = libinput_event_tablet_pad_get_strip_number(native);
        e.source = libinput_event_tablet_pad_get_strip_source(native) == LIBINPUT_TABLET_PAD_STRIP_SOURCE_FINGER ?
            CZTabletPadEvent::Finger : CZTabletPadEvent::Unknown;
        const double pos { libinput_event_tablet_pad_get_strip_position(native) };
        e.stopped = pos < 0.; // -1
        e.pos = e.stopped ? 0.f : pos;
        send(e);
        break;
    }
#ifdef LOUVRE_LIBINPUT_1_26
    case LIBINPUT_EVENT_TABLET_PAD_DIAL:
    {
        CZTabletPadDialEvent e {};
        e.dial = libinput_event_tablet_pad_get_dial_number(native);
        e.delta120 = std::lround(libinput_event_tablet_pad_get_dial_delta_v120(native));
        send(e);
        break;
    }
#endif
    default:
        break;
    }
}
