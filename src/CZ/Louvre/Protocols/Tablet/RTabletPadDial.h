#ifndef RTABLETPADDIAL_H
#define RTABLETPADDIAL_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::Tablet::RTabletPadDial final : public LResource
{
public:

    /// Index of the dial in the pad
    UInt32 index() const noexcept { return m_index; }

    /// `nullptr` if the client destroyed it
    RTabletPadGroup *group() const noexcept { return m_group; }

    /******************** REQUESTS ********************/

    static void set_feedback(wl_client *client, wl_resource *resource, const char *description, UInt32 serial);
    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    /// Everything in the event and its frame
    void dial(const CZTabletPadDialEvent &event) noexcept;

private:
    friend class RTabletPadGroup;
    RTabletPadDial(RTabletPadGroup *group, UInt32 index) noexcept;
    ~RTabletPadDial() noexcept = default;
    CZWeak<RTabletPadGroup> m_group;
    UInt32 m_index;
};

#endif // RTABLETPADDIAL_H
