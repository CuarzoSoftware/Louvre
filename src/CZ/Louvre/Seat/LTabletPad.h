#ifndef LTABLETPAD_H
#define LTABLETPAD_H

#include <CZ/Louvre/LObject.h>
#include <CZ/Core/CZTabletPadInfo.h>
#include <CZ/Core/CZWeak.h>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

/**
 * @brief The pad of a graphics tablet: its buttons, rings, strips and dials.
 *
 * Created by LTablet when it's plugged in, and destroyed when it's unplugged.
 *
 * A pad has no position. Its buttons work like keyboard shortcuts: by default it follows the keyboard focus, even
 * with the tools away from the tablet. See LTablet::keyboardFocusChanged().
 *
 * @see LTablet::pads()
 */
class CZ::LTabletPad final : public LObject
{
public:

    /** @brief The kinds of controls of a pad. */
    enum Control
    {
        Button, ///< A button
        Ring,   ///< A ring
        Strip,  ///< A strip
        Dial    ///< A dial
    };

    /** @brief What a client does with a control, see LTablet::padFeedbackRequest(). */
    struct Feedback
    {
        LClient *client;         ///< The client.
        Control control;         ///< The kind of control.
        UInt32 index;            ///< Index of the control in the pad.
        UInt32 group;            ///< Index of its group.
        UInt32 mode;             ///< The mode of the group it's for.
        std::string description; ///< What it does, to show it to the user. Empty if nothing.
    };

    /** @brief The input device of the pad. */
    const std::shared_ptr<CZInputDevice> &device() const noexcept { return m_device; }

    /** @brief Its buttons, rings, strips and dials, and their groups. */
    const CZTabletPadInfo &info() const noexcept;

    /**
     * @brief The tablet it's part of.
     *
     * That's the one with the same CZInputDevice::groupId. If there's none (e.g. it's a remote), the first one
     * plugged in, or `nullptr` if there are no tablets.
     */
    const std::shared_ptr<CZInputDevice> &tablet() const noexcept { return m_tablet; }

    /** @brief The current mode of a group, 0 if it has no others. */
    UInt32 mode(UInt32 group) const noexcept { return group < m_modes.size() ? m_modes[group] : 0; }

    /** @brief The indices of its buttons being pressed. */
    const std::unordered_set<UInt32> &pressedButtons() const noexcept { return m_pressedButtons; }

    /**
     * @name Focus
     *
     * Send the events of the pad to a client, with the [Tablet](https://wayland.app/protocols/tablet-v2) protocol.
     */
///@{

    /**
     * @brief The surface set with setFocus(), `nullptr` if none.
     *
     * Independent of the keyboard's and of those of the tools.
     */
    LSurface *focus() const noexcept { return m_focus; }

    /**
     * @brief Whether a client can get the events of this pad, that is, if it uses the Tablet protocol.
     *
     * Always `false` while there's no tablet().
     */
    bool isSupportedBy(const LClient *client) const noexcept;

    /**
     * @brief Sets the surface that gets the events of the pad, `nullptr` for none.
     *
     * The previous one is told that the pad left it, after releasing what was pressed on it. The new one gets the mode
     * of each group, but not the buttons already pressed.
     *
     * If the client doesn't support it (see isSupportedBy()) it gets nothing, unless it does so later.
     */
    void setFocus(LSurface *surface) noexcept;

    /** @brief Sends a button event to the focus(). Releases are ignored if it didn't get the press. */
    void sendButtonEvent(const CZTabletPadButtonEvent &event) noexcept;

    /** @brief Sends a ring event to the focus(). */
    void sendRingEvent(const CZTabletPadRingEvent &event) noexcept;

    /** @brief Sends a strip event to the focus(). */
    void sendStripEvent(const CZTabletPadStripEvent &event) noexcept;

    /** @brief Sends a dial event to the focus(). */
    void sendDialEvent(const CZTabletPadDialEvent &event) noexcept;

    /** @brief Tells the focus() that a group switched to another mode. */
    void sendModeEvent(const CZTabletPadModeEvent &event) noexcept;

///@}

private:
    friend class LTablet;
    friend class Protocols::Tablet::RTabletSeat;
    friend class Protocols::Tablet::RTabletPad;
    LTabletPad(std::shared_ptr<CZInputDevice> device) noexcept;
    ~LTabletPad() noexcept;
    void setTablet(const std::shared_ptr<CZInputDevice> &tablet) noexcept;
    void enterFocus(Protocols::Tablet::RTabletPad *res = nullptr) noexcept; // All of its client's if nullptr
    void leaveFocus() noexcept;

    std::shared_ptr<CZInputDevice> m_device;
    std::shared_ptr<CZInputDevice> m_tablet;
    std::vector<UInt32> m_modes; // Of each group
    std::unordered_set<UInt32> m_pressedButtons;
    std::unordered_set<UInt32> m_touchedRings; // With a finger
    std::unordered_set<UInt32> m_touchedStrips;
    std::vector<Protocols::Tablet::RTabletPad*> m_resources; // Of all clients
    CZWeak<LSurface> m_focus;
};

#endif // LTABLETPAD_H
