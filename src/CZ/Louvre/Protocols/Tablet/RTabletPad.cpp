#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletSeat.h>
#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPad.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadGroup.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTime.h>
#include <CZ/Core/Events/CZTabletPadButtonEvent.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>
#include <CZ/Core/Events/CZTabletPadModeEvent.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <CZ/Core/Utils/CZVectorUtils.h>
#include <algorithm>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_pad_v2_interface imp
{
    .set_feedback = &RTabletPad::set_feedback,
    .destroy = &RTabletPad::destroy
};

RTabletPad::RTabletPad(RTabletSeat *seat, LTabletPad *pad) noexcept :
    LResource(
        seat->client(),
        &zwp_tablet_pad_v2_interface,
        seat->version(),
        0,
        &imp),
    m_pad(pad),
    m_seatId(seat->seatId())
{
    pad->m_resources.emplace_back(this);
}

RTabletPad::~RTabletPad() noexcept
{
    if (m_pad)
        CZVectorUtils::RemoveOneUnordered(m_pad->m_resources, this);
}

RTablet *RTabletPad::findTablet() const noexcept
{
    return m_pad ? RTablet::Find(m_seatId, m_pad->tablet().get()) : nullptr;
}

RTabletPadGroup *RTabletPad::group(UInt32 index) const noexcept
{
    return index < m_groups.size() ? m_groups[index].get() : nullptr;
}

/******************** REQUESTS ********************/

void RTabletPad::set_feedback(wl_client */*client*/, wl_resource *resource, UInt32 button, const char *description, UInt32 serial)
{
    auto &res { *static_cast<RTabletPad*>(wl_resource_get_user_data(resource)) };

    if (!res.pad())
        return;

    const auto &groups { res.pad()->info().groups };

    for (size_t i = 0; i < groups.size(); i++)
    {
        if (std::find(groups[i].buttons.begin(), groups[i].buttons.end(), button) == groups[i].buttons.end())
            continue;

        if (auto *group { res.group(i) })
            group->setFeedback(LTabletPad::Button, button, description, serial);

        return;
    }
}

void RTabletPad::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletPad::describe() noexcept
{
    const auto &info { m_pad->info() };

    for (size_t i = 0; i < info.groups.size(); i++)
    {
        auto *group { new RTabletPadGroup(this, i) };
        m_groups.emplace_back(group);
        zwp_tablet_pad_v2_send_group(resource(), group->resource());
        group->describe(info.groups[i]);
    }

    if (!m_pad->device()->path.empty())
        zwp_tablet_pad_v2_send_path(resource(), m_pad->device()->path.c_str());

    if (info.buttonCount > 0)
        zwp_tablet_pad_v2_send_buttons(resource(), info.buttonCount);

    zwp_tablet_pad_v2_send_done(resource());
}

void RTabletPad::removed() noexcept
{
    leave(CZTime::Ms(), CZTime::NextSerial());
    m_pad.reset();
    zwp_tablet_pad_v2_send_removed(resource());
}

void RTabletPad::enter(UInt32 ms, UInt32 serial, Wayland::RWlSurface *surface) noexcept
{
    auto *tablet { findTablet() };

    if (!tablet || !surface)
        return;

    m_entered = true;
    m_surface.reset(surface);
    zwp_tablet_pad_v2_send_enter(resource(), serial, tablet->resource(), surface->resource());

    for (auto &group : m_groups)
        if (group)
            group->modeSwitch(ms, m_pad->mode(group->index()));
}

void RTabletPad::leave(UInt32 ms, UInt32 serial) noexcept
{
    if (!m_entered)
        return;

    while (!m_buttons.empty())
    {
        CZTabletPadButtonEvent e {};
        e.ms = ms;
        e.button = *m_buttons.begin();
        e.pressed = false;
        button(e);
    }

    for (auto &group : m_groups)
        if (group)
            group->stop(ms);

    m_entered = false;

    // If the client destroyed the surface there's nothing to refer to
    if (m_surface)
        zwp_tablet_pad_v2_send_leave(resource(), serial, m_surface->resource());

    m_surface.reset();
}

void RTabletPad::button(const CZTabletPadButtonEvent &event) noexcept
{
    if (event.pressed ? !m_buttons.insert(event.button).second : m_buttons.erase(event.button) == 0)
        return;

    zwp_tablet_pad_v2_send_button(resource(), event.ms, event.button,
        event.pressed ? ZWP_TABLET_PAD_V2_BUTTON_STATE_PRESSED : ZWP_TABLET_PAD_V2_BUTTON_STATE_RELEASED);
}

void RTabletPad::ring(const CZTabletPadRingEvent &event) noexcept
{
    if (auto *g { group(event.group) })
        g->ring(event);
}

void RTabletPad::strip(const CZTabletPadStripEvent &event) noexcept
{
    if (auto *g { group(event.group) })
        g->strip(event);
}

void RTabletPad::dial(const CZTabletPadDialEvent &event) noexcept
{
    if (auto *g { group(event.group) })
        g->dial(event);
}

void RTabletPad::mode(const CZTabletPadModeEvent &event) noexcept
{
    if (auto *g { group(event.group) })
        g->modeSwitch(event.ms, event.mode);
}
