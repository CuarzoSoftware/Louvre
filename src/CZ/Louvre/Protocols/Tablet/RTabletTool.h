#ifndef RTABLETTOOL_H
#define RTABLETTOOL_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZTabletToolSample.h>
#include <CZ/Core/CZWeak.h>
#include <memory>
#include <unordered_set>

class CZ::Protocols::Tablet::RTabletTool final : public LResource
{
public:

    /// See RTabletSeat::seatId()
    UInt64 seatId() const noexcept { return m_seatId; }

    /// `nullptr` once removed
    LTabletTool *tool() const noexcept { return m_tool; }

    /// Whether it's over one of the client's surfaces: proximity_in was sent, but not proximity_out
    bool entered() const noexcept { return m_entered; }

    /// Serial of the last proximity_in
    UInt32 enterSerial() const noexcept { return m_enterSerial; }

    /// The last cursor the client set for this tool, `nullptr` if none
    const std::shared_ptr<LCursorSource> &cursor() const noexcept { return m_cursor; }

    /// Changes cursor(), and shows it if the compositor accepts it
    void setCursor(std::shared_ptr<LCursorSource> source) noexcept;

    /// The client's object for a tablet, `nullptr` if it destroyed it
    RTablet *findTablet(const CZInputDevice *device) const noexcept;

    /******************** REQUESTS ********************/

    static void set_cursor(wl_client *client, wl_resource *resource, UInt32 serial, wl_resource *surface, Int32 hotspot_x, Int32 hotspot_y);
    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    /// Everything about it: type, serial, id, capabilities and done
    void describe() noexcept;
    void removed() noexcept;

    void proximityIn(const CZTabletToolEnterEvent &event, RTablet *tablet, Wayland::RWlSurface *surface) noexcept;

    /// Also what it needs before: the release of the buttons and of the tip
    void proximityOut(UInt32 ms) noexcept;

    void down(const CZTabletToolTipEvent &event) noexcept;
    void button(const CZTabletToolButtonEvent &event) noexcept;

    /// These return whether something was sent. The releases of what wasn't pressed on the client aren't.
    bool up() noexcept;
    bool axes(const CZTabletToolSample &sample, CZBitset<CZTabletToolSample::Axis> which, SkPoint pos) noexcept;

    void frame(UInt32 ms) noexcept;

    /// Whether the client knows this button is pressed
    bool isPressed(UInt32 button) const noexcept { return m_buttons.contains(button); }

private:
    friend class RTabletSeat;
    RTabletTool(RTabletSeat *seat, LTabletTool *tool) noexcept;
    ~RTabletTool() noexcept;
    CZWeak<LTabletTool> m_tool;
    std::shared_ptr<LCursorSource> m_cursor;
    std::unordered_set<UInt32> m_buttons; // Pressed on the client
    UInt64 m_seatId;
    UInt32 m_enterSerial { 0 };
    bool m_entered { false };
    bool m_down { false };
};

#endif // RTABLETTOOL_H
