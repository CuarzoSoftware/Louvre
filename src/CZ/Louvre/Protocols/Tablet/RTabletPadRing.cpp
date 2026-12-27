#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadGroup.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadRing.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_pad_ring_v2_interface imp
{
    .set_feedback = &RTabletPadRing::set_feedback,
    .destroy = &RTabletPadRing::destroy
};

RTabletPadRing::RTabletPadRing(RTabletPadGroup *group, UInt32 index) noexcept :
    LResource(
        group->client(),
        &zwp_tablet_pad_ring_v2_interface,
        group->version(),
        0,
        &imp),
    m_group(group),
    m_index(index)
{}

/******************** REQUESTS ********************/

void RTabletPadRing::set_feedback(wl_client */*client*/, wl_resource *resource, const char *description, UInt32 serial)
{
    auto &res { *static_cast<RTabletPadRing*>(wl_resource_get_user_data(resource)) };

    if (res.group())
        res.group()->setFeedback(LTabletPad::Ring, res.index(), description, serial);
}

void RTabletPadRing::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletPadRing::ring(const CZTabletPadRingEvent &event) noexcept
{
    if (event.stopped)
    {
        stop(event.ms);
        return;
    }

    // Only fingers can be lifted
    m_touched = event.source == CZTabletPadEvent::Finger;

    if (m_touched)
        zwp_tablet_pad_ring_v2_send_source(resource(), ZWP_TABLET_PAD_RING_V2_SOURCE_FINGER);

    zwp_tablet_pad_ring_v2_send_angle(resource(), wl_fixed_from_double(event.degrees));
    zwp_tablet_pad_ring_v2_send_frame(resource(), event.ms);
}

void RTabletPadRing::stop(UInt32 ms) noexcept
{
    if (!m_touched)
        return;

    m_touched = false;
    zwp_tablet_pad_ring_v2_send_source(resource(), ZWP_TABLET_PAD_RING_V2_SOURCE_FINGER);
    zwp_tablet_pad_ring_v2_send_stop(resource());
    zwp_tablet_pad_ring_v2_send_frame(resource(), ms);
}
