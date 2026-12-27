#ifndef RTABLETSEAT_H
#define RTABLETSEAT_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>
#include <memory>

class CZ::Protocols::Tablet::RTabletSeat final : public LResource
{
public:

    /**
     * Identifies this seat. Its tablets and tools have it too: they outlive it, and a tool can only
     * refer to tablets of its own seat.
     */
    UInt64 seatId() const noexcept { return m_seatId; }

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    void tabletAdded(const std::shared_ptr<CZInputDevice> &device) noexcept;
    void toolAdded(LTabletTool *tool) noexcept;

    /// Also enters the focused surface, if it's one of the client's
    void padAdded(LTabletPad *pad) noexcept;

private:
    friend class GTabletManager;
    RTabletSeat(GTabletManager *manager, UInt32 id) noexcept;
    ~RTabletSeat() noexcept;
    CZWeak<LTablet> m_tablet;
    UInt64 m_seatId;
};

#endif // RTABLETSEAT_H
