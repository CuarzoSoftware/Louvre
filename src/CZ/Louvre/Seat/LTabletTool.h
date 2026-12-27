#ifndef LTABLETTOOL_H
#define LTABLETTOOL_H

#include <CZ/Louvre/LObject.h>
#include <CZ/Core/CZTabletTool.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/Core/Events/CZInputEvent.h>
#include <CZ/skia/core/SkPoint.h>
#include <memory>
#include <unordered_set>
#include <vector>

/**
 * @brief A tool (e.g. a pen) used on a graphics tablet.
 *
 * Created by LTablet the first time the tool comes near a tablet, and kept afterwards: tools with a serial number
 * (see CZTabletTool::serial) until LTablet is destroyed, the others until their tablet is unplugged.
 *
 * @see LTablet::tools()
 */
class CZ::LTabletTool final : public LObject
{
public:

    /** @brief What kind of tool it is, its axes and its serial number. */
    const std::shared_ptr<CZTabletTool> &tool() const noexcept { return m_tool; }

    /** @brief The tablet it's used on, or the last one if it isn't near any. */
    const std::shared_ptr<CZInputDevice> &device() const noexcept { return m_device; }

    /** @brief Whether it's near its tablet or touching it. */
    bool inProximity() const noexcept { return m_inProximity; }

    /** @brief Whether its tip is touching the tablet. */
    bool isDown() const noexcept { return m_down; }

    /** @brief The codes of its buttons being pressed (e.g. `BTN_STYLUS`). The tip isn't one, see isDown(). */
    const std::unordered_set<UInt32> &pressedButtons() const noexcept { return m_pressedButtons; }

    /**
     * @brief Whether anything is pressed: its tip, its buttons, or a pointer button with sendPointerButton().
     *
     * Meanwhile its events should go to the same place, see LTablet::updateToolFocus().
     */
    bool isHeld() const noexcept { return m_down || !m_pressedButtons.empty() || !m_pointerButtons.empty(); }

    /** @brief Where it is, in compositor-global coordinates (see LTablet::toGlobal()). */
    SkPoint globalPos() const noexcept { return m_globalPos; }

    /**
     * @brief The output its tablet covers.
     *
     * Asked to LTablet::outputFor() each time the tool comes near the tablet. `nullptr` if there are no outputs.
     */
    LOutput *output() const noexcept;

    /**
     * @brief Whether it's used like a mouse (@ref CZTabletTool::Mouse and @ref CZTabletTool::Lens).
     *
     * These move the cursor from where it is, instead of to the point of the tablet they are at.
     */
    bool isRelative() const noexcept { return m_tool->type == CZTabletTool::Mouse || m_tool->type == CZTabletTool::Lens; }

    /** @brief The complete state of the tool in its last event, `nullptr` before the first one. */
    const std::shared_ptr<const CZTabletToolSample> &sample() const noexcept { return m_sample; }

    /**
     * @name Focus
     *
     * Send the events of the tool to a client, with the [Tablet](https://wayland.app/protocols/tablet-v2) protocol.
     */
///@{

    /**
     * @brief The surface getting the events of the tool, `nullptr` if none.
     *
     * Independent of the pointer's and the keyboard's.
     */
    LSurface *focus() const noexcept { return m_focus; }

    /**
     * @brief Whether a client can get the events of this tool, that is, if it uses the Tablet protocol.
     */
    bool isSupportedBy(const LClient *client) const noexcept;

    /**
     * @brief Sets the surface that gets the events of the tool.
     *
     * The previous one is told that the tool left it, after releasing what was pressed on it. The new one gets the
     * complete state of the tool.
     *
     * If `nullptr` is passed, or the client doesn't support it (see isSupportedBy()), no surface gets them.
     */
    void setFocus(LSurface *surface) noexcept;

    /** @brief Sends the axes that changed (see CZTabletToolSample::changedAxes) to the focus(). */
    void sendMoveEvent(const CZTabletToolMoveEvent &event) noexcept;

    /** @brief Sends a touch or lift of the tip to the focus(). Lifts are ignored if it didn't get the touch. */
    void sendTipEvent(const CZTabletToolTipEvent &event) noexcept;

    /** @brief Sends a button event to the focus(). Releases are ignored if it didn't get the press. */
    void sendButtonEvent(const CZTabletToolButtonEvent &event) noexcept;

    /** @brief The cursor set by the client of the focus() for this tool, `nullptr` if none. */
    std::shared_ptr<LCursorSource> cursorSource() const noexcept;

    /** @brief Moves the cursor to globalPos() without sending pointer events, and shows the cursorSource() if there's a focus(). */
    void moveCursor() noexcept;

///@}

    /**
     * @name Pointer Emulation
     *
     * Turn the events of the tool into pointer events for LPointer, with CZInputEvent::pen set.
     */
///@{

    /**
     * @brief Moves the pointer to globalPos().
     *
     * @param event The event of the tool.
     * @param force Also if it's there already, e.g. to update what's under it.
     */
    void sendPointerMove(const CZInputEvent &event, bool force = false) noexcept;

    /**
     * @brief Presses or releases a pointer button.
     *
     * Buttons already pressed or released are ignored.
     *
     * @param event The event of the tool.
     * @param button The code of the pointer button (e.g. `BTN_LEFT`), see PointerButton().
     * @param pressed Whether it's pressed or released.
     */
    void sendPointerButton(const CZInputEvent &event, UInt32 button, bool pressed) noexcept;

    /** @brief Scrolls as much as the wheel of the tool turned, if it did. */
    void sendPointerScroll(const CZInputEvent &event) noexcept;

    /** @brief Releases the pointer buttons still pressed with sendPointerButton(). */
    void releasePointerButtons(const CZInputEvent &event) noexcept;

    /** @brief Whether there are pointer buttons pressed with sendPointerButton() or continueAsPointer(). */
    bool pressesPointer() const noexcept { return !m_pointerButtons.empty(); }

    /**
     * @brief Turns a press of the tip that a client got into one of the pointer.
     *
     * The focus() is unset, so the client sees the tip lifted, and the left button of the pointer counts as pressed until
     * it's really lifted. No press is sent to anyone.
     *
     * For what clients ask for with the tip down but the pointer does, e.g. moving a toplevel or dragging something.
     */
    void continueAsPointer() noexcept;

    /**
     * @brief The pointer button for a button of a tool.
     *
     * The first button of a pen (`BTN_STYLUS`) is the right one and the second (`BTN_STYLUS2`) the middle one.
     * Those of mice (e.g. `BTN_LEFT`) are the same.
     */
    static UInt32 PointerButton(UInt32 toolButton) noexcept;

///@}

private:
    friend class LTablet;
    friend class Protocols::Tablet::RTabletTool;
    LTabletTool(std::shared_ptr<CZTabletTool> tool) noexcept;
    ~LTabletTool() noexcept;
    void leaveFocus() noexcept;

    std::shared_ptr<CZTabletTool> m_tool;
    std::shared_ptr<CZInputDevice> m_device;
    std::shared_ptr<const CZTabletToolSample> m_sample; // The last one
    std::unordered_set<UInt32> m_pressedButtons;
    std::unordered_set<UInt32> m_pointerButtons; // Pressed with sendPointerButton()
    std::vector<Protocols::Tablet::RTabletTool*> m_resources; // Of all clients
    CZWeak<LSurface> m_focus;
    CZWeak<LOutput> m_output;
    SkPoint m_globalPos { 0.f, 0.f };
    SkPoint m_globalDelta { 0.f, 0.f }; // Since the previous event
    UInt32 m_ms { 0 }; // Of the last event
    bool m_inProximity { false };
    bool m_down { false };
};

#endif // LTABLETTOOL_H
