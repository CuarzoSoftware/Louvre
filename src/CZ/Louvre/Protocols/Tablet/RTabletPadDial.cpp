#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadGroup.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPadDial.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_pad_dial_v2_interface imp
{
    .set_feedback = &RTabletPadDial::set_feedback,
    .destroy = &RTabletPadDial::destroy
};

RTabletPadDial::RTabletPadDial(RTabletPadGroup *group, UInt32 index) noexcept :
    LResource(
        group->client(),
        &zwp_tablet_pad_dial_v2_interface,
        group->version(),
        0,
        &imp),
    m_group(group),
    m_index(index)
{}

/******************** REQUESTS ********************/

void RTabletPadDial::set_feedback(wl_client */*client*/, wl_resource *resource, const char *description, UInt32 serial)
{
    auto &res { *static_cast<RTabletPadDial*>(wl_resource_get_user_data(resource)) };

    if (res.group())
        res.group()->setFeedback(LTabletPad::Dial, res.index(), description, serial);
}

void RTabletPadDial::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletPadDial::dial(const CZTabletPadDialEvent &event) noexcept
{
    // Not allowed by the protocol
    if (event.delta120 == 0)
        return;

    zwp_tablet_pad_dial_v2_send_delta(resource(), event.delta120);
    zwp_tablet_pad_dial_v2_send_frame(resource(), event.ms);
}
