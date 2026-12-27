#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadGroup.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadStrip.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <algorithm>
#include <cmath>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_pad_strip_v2_interface imp
{
    .set_feedback = &RTabletPadStrip::set_feedback,
    .destroy = &RTabletPadStrip::destroy
};

RTabletPadStrip::RTabletPadStrip(RTabletPadGroup *group, UInt32 index) noexcept :
    LResource(
        group->client(),
        &zwp_tablet_pad_strip_v2_interface,
        group->version(),
        0,
        &imp),
    m_group(group),
    m_index(index)
{}

/******************** REQUESTS ********************/

void RTabletPadStrip::set_feedback(wl_client */*client*/, wl_resource *resource, const char *description, UInt32 serial)
{
    auto &res { *static_cast<RTabletPadStrip*>(wl_resource_get_user_data(resource)) };

    if (res.group())
        res.group()->setFeedback(LTabletPad::Strip, res.index(), description, serial);
}

void RTabletPadStrip::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletPadStrip::strip(const CZTabletPadStripEvent &event) noexcept
{
    if (event.stopped)
    {
        stop(event.ms);
        return;
    }

    // Only fingers can be lifted
    m_touched = event.source == CZTabletPadEvent::Finger;

    if (m_touched)
        zwp_tablet_pad_strip_v2_send_source(resource(), ZWP_TABLET_PAD_STRIP_V2_SOURCE_FINGER);

    zwp_tablet_pad_strip_v2_send_position(resource(), UInt32(std::lround(std::clamp(event.pos, 0.f, 1.f) * 65535.f)));
    zwp_tablet_pad_strip_v2_send_frame(resource(), event.ms);
}

void RTabletPadStrip::stop(UInt32 ms) noexcept
{
    if (!m_touched)
        return;

    m_touched = false;
    zwp_tablet_pad_strip_v2_send_source(resource(), ZWP_TABLET_PAD_STRIP_V2_SOURCE_FINGER);
    zwp_tablet_pad_strip_v2_send_stop(resource());
    zwp_tablet_pad_strip_v2_send_frame(resource(), ms);
}
