#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/GTabletManager.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletSeat.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletTool.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPad.h>
#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Seat/LTabletTool.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_seat_v2_interface imp
{
    .destroy = &RTabletSeat::destroy
};

RTabletSeat::RTabletSeat(GTabletManager *manager, UInt32 id) noexcept :
    LResource(
        manager->client(),
        &zwp_tablet_seat_v2_interface,
        manager->version(),
        id,
        &imp),
    m_tablet(seat()->tablet())
{
    static UInt64 lastId { 0 };
    m_seatId = ++lastId;

    if (!m_tablet)
        return;

    m_tablet->m_seatRes.emplace_back(this);

    for (const auto &device : m_tablet->devices())
        tabletAdded(device);

    for (LTabletTool *tool : m_tablet->tools())
        toolAdded(tool);

    // After the tablets: they enter with one
    for (LTabletPad *pad : m_tablet->pads())
        padAdded(pad);
}

RTabletSeat::~RTabletSeat() noexcept
{
    if (m_tablet)
        CZVectorUtils::RemoveOneUnordered(m_tablet->m_seatRes, this);
}

/******************** REQUESTS ********************/

void RTabletSeat::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTabletSeat::tabletAdded(const std::shared_ptr<CZInputDevice> &device) noexcept
{
    if (!m_tablet)
        return;

    auto *tablet { new RTablet(this, m_tablet, device) };
    zwp_tablet_seat_v2_send_tablet_added(resource(), tablet->resource());
    tablet->describe();
}

void RTabletSeat::toolAdded(LTabletTool *tool) noexcept
{
    auto *rTool { new RTabletTool(this, tool) };
    zwp_tablet_seat_v2_send_tool_added(resource(), rTool->resource());
    rTool->describe();
}

void RTabletSeat::padAdded(LTabletPad *pad) noexcept
{
    auto *rPad { new RTabletPad(this, pad) };
    zwp_tablet_seat_v2_send_pad_added(resource(), rPad->resource());
    rPad->describe();
    pad->enterFocus(rPad);
}
