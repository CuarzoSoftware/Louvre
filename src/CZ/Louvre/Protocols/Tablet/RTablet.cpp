#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletSeat.h>
#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_v2_interface imp
{
    .destroy = &RTablet::destroy
};

RTablet::RTablet(RTabletSeat *seat, LTablet *tablet, const std::shared_ptr<CZInputDevice> &device) noexcept :
    LResource(
        seat->client(),
        &zwp_tablet_v2_interface,
        seat->version(),
        0,
        &imp),
    m_tablet(tablet),
    m_device(device),
    m_seatId(seat->seatId())
{
    tablet->m_tabletRes.emplace_back(this);
}

RTablet::~RTablet() noexcept
{
    if (m_tablet)
        CZVectorUtils::RemoveOneUnordered(m_tablet->m_tabletRes, this);
}

RTablet *RTablet::Find(UInt64 seatId, const CZInputDevice *device) noexcept
{
    if (!device || !seat()->tablet())
        return nullptr;

    for (RTablet *tablet : seat()->tablet()->m_tabletRes)
        if (tablet->seatId() == seatId && tablet->device().get() == device)
            return tablet;

    return nullptr;
}

/******************** REQUESTS ********************/

void RTablet::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RTablet::describe() noexcept
{
    if (!m_device->name.empty())
        zwp_tablet_v2_send_name(resource(), m_device->name.c_str());

    if (m_device->vendorId != 0 || m_device->productId != 0)
        zwp_tablet_v2_send_id(resource(), m_device->vendorId, m_device->productId);

    if (!m_device->path.empty())
        zwp_tablet_v2_send_path(resource(), m_device->path.c_str());

    if (version() >= ZWP_TABLET_V2_BUSTYPE_SINCE_VERSION && m_device->busType != 0)
        zwp_tablet_v2_send_bustype(resource(), m_device->busType);

    zwp_tablet_v2_send_done(resource());
}

void RTablet::removed() noexcept
{
    m_device.reset();
    zwp_tablet_v2_send_removed(resource());
}
