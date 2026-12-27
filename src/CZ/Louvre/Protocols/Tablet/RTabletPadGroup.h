#ifndef RTABLETPADGROUP_H
#define RTABLETPADGROUP_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Core/CZTabletPadInfo.h>
#include <CZ/Core/CZWeak.h>
#include <vector>

class CZ::Protocols::Tablet::RTabletPadGroup final : public LResource
{
public:

    /// Index of the group in the pad
    UInt32 index() const noexcept { return m_index; }

    /// `nullptr` once removed
    LTabletPad *pad() const noexcept { return m_pad; }

    /// Serial of the last mode_switch, 0 if none
    UInt32 modeSerial() const noexcept { return m_modeSerial; }

    /// Tells the compositor what the client does with a control of the group. Ignored if the serial isn't modeSerial().
    void setFeedback(LTabletPad::Control control, UInt32 index, const char *description, UInt32 serial) noexcept;

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    /// Everything about it: buttons, rings, strips, dials, modes and done
    void describe(const CZTabletPadInfo::Group &info) noexcept;
    void modeSwitch(UInt32 ms, UInt32 mode) noexcept;

    /// Lifts the fingers from its rings and strips
    void stop(UInt32 ms) noexcept;

    /// These do nothing if it isn't in the group
    void ring(const CZTabletPadRingEvent &event) noexcept;
    void strip(const CZTabletPadStripEvent &event) noexcept;
    void dial(const CZTabletPadDialEvent &event) noexcept;

private:
    friend class RTabletPad;
    RTabletPadGroup(RTabletPad *pad, UInt32 index) noexcept;
    ~RTabletPadGroup() noexcept = default;
    CZWeak<LTabletPad> m_pad;
    std::vector<CZWeak<RTabletPadRing>> m_rings;
    std::vector<CZWeak<RTabletPadStrip>> m_strips;
    std::vector<CZWeak<RTabletPadDial>> m_dials;
    UInt32 m_index;
    UInt32 m_mode { 0 }; // The client's
    UInt32 m_modeSerial { 0 };
};

#endif // RTABLETPADGROUP_H
