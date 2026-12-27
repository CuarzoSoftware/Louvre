#ifndef RTABLETPADRING_H
#define RTABLETPADRING_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::Tablet::RTabletPadRing final : public LResource
{
public:

    /// Index of the ring in the pad
    UInt32 index() const noexcept { return m_index; }

    /// `nullptr` if the client destroyed it
    RTabletPadGroup *group() const noexcept { return m_group; }

    /******************** REQUESTS ********************/

    static void set_feedback(wl_client *client, wl_resource *resource, const char *description, UInt32 serial);
    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    /// Everything in the event and its frame
    void ring(const CZTabletPadRingEvent &event) noexcept;

    /// If a finger is on it for the client, tells it that it was lifted
    void stop(UInt32 ms) noexcept;

private:
    friend class RTabletPadGroup;
    RTabletPadRing(RTabletPadGroup *group, UInt32 index) noexcept;
    ~RTabletPadRing() noexcept = default;
    CZWeak<RTabletPadGroup> m_group;
    UInt32 m_index;
    bool m_touched { false }; // The client expects a stop event
};

#endif // RTABLETPADRING_H
