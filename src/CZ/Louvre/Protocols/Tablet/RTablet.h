#ifndef RTABLET_H
#define RTABLET_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>
#include <memory>

class CZ::Protocols::Tablet::RTablet final : public LResource
{
public:

    /// See RTabletSeat::seatId()
    UInt64 seatId() const noexcept { return m_seatId; }

    /// `nullptr` once unplugged
    const std::shared_ptr<CZInputDevice> &device() const noexcept { return m_device; }

    /// The object of a seat for a tablet, `nullptr` if the client destroyed it
    static RTablet *Find(UInt64 seatId, const CZInputDevice *device) noexcept;

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    /// Everything about it: name, id, path, bus type and done
    void describe() noexcept;
    void removed() noexcept;

private:
    friend class RTabletSeat;
    RTablet(RTabletSeat *seat, LTablet *tablet, const std::shared_ptr<CZInputDevice> &device) noexcept;
    ~RTablet() noexcept;
    CZWeak<LTablet> m_tablet;
    std::shared_ptr<CZInputDevice> m_device;
    UInt64 m_seatId;
};

#endif // RTABLET_H
