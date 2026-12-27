#ifndef RTABLETPAD_H
#define RTABLETPAD_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>
#include <unordered_set>
#include <vector>

class CZ::Protocols::Tablet::RTabletPad final : public LResource
{
public:

    /// See RTabletSeat::seatId()
    UInt64 seatId() const noexcept { return m_seatId; }

    /// `nullptr` once removed
    LTabletPad *pad() const noexcept { return m_pad; }

    /// Whether one of the client's surfaces has its focus: enter was sent, but not leave
    bool entered() const noexcept { return m_entered; }

    /// The client's object for the tablet of the pad, `nullptr` if there's none or it destroyed it
    RTablet *findTablet() const noexcept;

    /******************** REQUESTS ********************/

    static void set_feedback(wl_client *client, wl_resource *resource, UInt32 button, const char *description, UInt32 serial);
    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    /// Everything about it: groups, path, buttons and done
    void describe() noexcept;
    void removed() noexcept;

    /// Also the mode of each group. Does nothing without a tablet, see findTablet().
    void enter(UInt32 ms, UInt32 serial, Wayland::RWlSurface *surface) noexcept;

    /// Also what it needs before: the release of the buttons, rings and strips
    void leave(UInt32 ms, UInt32 serial) noexcept;

    /// The releases of the buttons that weren't pressed on the client aren't sent
    void button(const CZTabletPadButtonEvent &event) noexcept;
    void ring(const CZTabletPadRingEvent &event) noexcept;
    void strip(const CZTabletPadStripEvent &event) noexcept;
    void dial(const CZTabletPadDialEvent &event) noexcept;
    void mode(const CZTabletPadModeEvent &event) noexcept;

private:
    friend class RTabletSeat;
    RTabletPad(RTabletSeat *seat, LTabletPad *pad) noexcept;
    ~RTabletPad() noexcept;
    RTabletPadGroup *group(UInt32 index) const noexcept;
    CZWeak<LTabletPad> m_pad;
    CZWeak<Wayland::RWlSurface> m_surface; // The one it entered
    std::vector<CZWeak<RTabletPadGroup>> m_groups;
    std::unordered_set<UInt32> m_buttons; // Pressed on the client
    UInt64 m_seatId;
    bool m_entered { false };
};

#endif // RTABLETPAD_H
