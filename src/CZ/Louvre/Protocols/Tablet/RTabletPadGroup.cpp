#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPad.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadGroup.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadRing.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadStrip.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadDial.h>
#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/CZTime.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_pad_group_v2_interface imp
{
    .destroy = &RTabletPadGroup::destroy
};

RTabletPadGroup::RTabletPadGroup(RTabletPad *pad, UInt32 index) noexcept :
    LResource(
        pad->client(),
        &zwp_tablet_pad_group_v2_interface,
        pad->version(),
        0,
        &imp),
    m_pad(pad->pad()),
    m_index(index)
{}

void RTabletPadGroup::setFeedback(LTabletPad::Control control, UInt32 index, const char *description, UInt32 serial) noexcept
{
    if (!m_pad || !seat()->tablet())
        return;

    if (m_modeSerial == 0 || serial != m_modeSerial)
    {
        LLog(CZTrace, CZLN, "Set feedback request without the serial of the last mode_switch event. Ignoring it...");
        return;
    }

    seat()->tablet()->padFeedbackRequest(*m_pad, LTabletPad::Feedback {
        .client = client(),
        .control = control,
        .index = index,
        .group = m_index,
        .mode = m_mode,
        .description = description
    });
}

/******************** REQUESTS ********************/

void RTabletPadGroup::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletPadGroup::describe(const CZTabletPadInfo::Group &info) noexcept
{
    wl_array buttons;
    wl_array_init(&buttons);

    for (UInt32 button : info.buttons)
        *static_cast<UInt32*>(wl_array_add(&buttons, sizeof(UInt32))) = button;

    zwp_tablet_pad_group_v2_send_buttons(resource(), &buttons);
    wl_array_release(&buttons);

    for (UInt32 i : info.rings)
    {
        auto *ring { new RTabletPadRing(this, i) };
        m_rings.emplace_back(ring);
        zwp_tablet_pad_group_v2_send_ring(resource(), ring->resource());
    }

    for (UInt32 i : info.strips)
    {
        auto *strip { new RTabletPadStrip(this, i) };
        m_strips.emplace_back(strip);
        zwp_tablet_pad_group_v2_send_strip(resource(), strip->resource());
    }

    if (version() >= ZWP_TABLET_PAD_GROUP_V2_DIAL_SINCE_VERSION)
    {
        for (UInt32 i : info.dials)
        {
            auto *dial { new RTabletPadDial(this, i) };
            m_dials.emplace_back(dial);
            zwp_tablet_pad_group_v2_send_dial(resource(), dial->resource());
        }
    }

    if (info.modes > 1)
        zwp_tablet_pad_group_v2_send_modes(resource(), info.modes);

    zwp_tablet_pad_group_v2_send_done(resource());
}

void RTabletPadGroup::modeSwitch(UInt32 ms, UInt32 mode) noexcept
{
    m_mode = mode;
    m_modeSerial = CZTime::NextSerial();
    zwp_tablet_pad_group_v2_send_mode_switch(resource(), ms, m_modeSerial, mode);
}

void RTabletPadGroup::stop(UInt32 ms) noexcept
{
    for (auto &ring : m_rings)
        if (ring)
            ring->stop(ms);

    for (auto &strip : m_strips)
        if (strip)
            strip->stop(ms);
}

void RTabletPadGroup::ring(const CZTabletPadRingEvent &event) noexcept
{
    for (auto &ring : m_rings)
        if (ring && ring->index() == event.ring)
            ring->ring(event);
}

void RTabletPadGroup::strip(const CZTabletPadStripEvent &event) noexcept
{
    for (auto &strip : m_strips)
        if (strip && strip->index() == event.strip)
            strip->strip(event);
}

void RTabletPadGroup::dial(const CZTabletPadDialEvent &event) noexcept
{
    for (auto &dial : m_dials)
        if (dial && dial->index() == event.dial)
            dial->dial(event);
}
