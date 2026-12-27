#ifndef LTABLET_H
#define LTABLET_H

#include <CZ/Louvre/LFactoryObject.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/skia/core/SkPoint.h>
#include <memory>
#include <vector>

/**
 * @brief Class for handling graphics tablet events
 *
 * @anchor ltablet_detailed
 *
 * Receives the events of tablet tools (e.g. pens) and pads from the input backend. Each physical tool has its
 * LTabletTool, see tools(), and each pad its LTabletPad, see pads().
 *
 * A tool generates events only while it's near a tablet: first a proximity event, then moves, touches of its tip and
 * buttons, and at last another proximity event. All of them carry the complete state of the tool in CZInputEvent::pen.
 *
 * Tablets have their own coordinates, from 0 to 1 in both axes. outputFor() chooses the output each one covers and
 * toGlobal() where in it each point is.
 *
 * There's a single cursor, which tools move too. What's under it gets the events in one of these ways, chosen each
 * time the tool moves with nothing pressed (see updateToolFocus()):
 *
 * - The clients that support the [Tablet](https://wayland.app/protocols/tablet-v2) protocol get the events of the tool
 *   itself, see LTabletTool::setFocus().
 * - Everything else gets pointer events made from them, see emulatesPointer() and LTabletTool::sendPointerMove().
 *
 * The events of the pads go to the surface with keyboard focus instead, see keyboardFocusChanged(). There's no
 * emulation: clients that don't support the protocol don't get them.
 */
class CZ::LTablet : public LFactoryObject
{
public:

    static constexpr LFactoryObject::Type FactoryObjectType = LFactoryObject::Type::LTablet;

    /**
     * @brief Constructor of the LTablet class.
     *
     * @param params Internal parameters provided in LCompositor::createObjectRequest().
     */
    LTablet(const void *params) noexcept;

    /**
     * @brief Destructor of the LTablet class.
     *
     * Invoked after LCompositor::onAnticipatedObjectDestruction().
     */
    ~LTablet() noexcept;

    /** @brief The tools used until now, also those that aren't near a tablet (see LTabletTool::inProximity()). */
    const std::vector<LTabletTool*> &tools() const noexcept { return m_tools; }

    /** @brief The pads plugged in. */
    const std::vector<LTabletPad*> &pads() const noexcept { return m_pads; }

    /** @brief The tablets plugged in, without their pads (see pads()). */
    const std::vector<std::shared_ptr<CZInputDevice>> &devices() const noexcept { return m_devices; }

    /** @brief Finds the LTabletTool of a tool, `nullptr` if it wasn't used yet. */
    LTabletTool *findTool(const CZTabletTool *tool) const noexcept;

    /** @brief Finds the tool that generated an event, `nullptr` if it isn't a tablet event or the tool is gone. */
    LTabletTool *findTool(const CZEvent &event) const noexcept;

    /** @brief Finds the LTabletPad of a device, `nullptr` if it isn't a pad or it was unplugged. */
    LTabletPad *findPad(const CZInputDevice *device) const noexcept;

    /**
     * @brief Whether a client can still make requests because of a tablet event it got (e.g. grabbing the keyboard with a popup).
     *
     * That is if the tool that generated it is over one of its surfaces or, once moved away from the tablet (e.g. after
     * a quick tap), if the client has the keyboard focus.
     */
    bool clientHasTool(const CZEvent &event, const LClient *client) const noexcept;

    /**
     * @brief Chooses what gets the events of a tool: the surface under it, or the pointer.
     *
     * Does nothing while something is pressed (see LTabletTool::isHeld()): the events go where the press went.
     *
     * If the surface at LTabletTool::globalPos() can get them (see LTabletTool::isSupportedBy() and emulatesPointer()),
     * it's set as the LTabletTool::focus() and the pointer loses its own. Otherwise the tool is left without focus.
     */
    void updateToolFocus(LTabletTool &tool) noexcept;

    /**
     * @brief Unsets the focus of the tools over a surface, or of all of them if `nullptr` is passed.
     *
     * @see LTabletTool::setFocus()
     */
    void clearFocus(const LSurface *surface = nullptr) noexcept;

    /**
     * @brief Moves every tool away from its tablet, and releases the pads.
     *
     * The tips and buttons still pressed are released, with the same events as if the user did it, but what was being
     * dragged and dropped with one is cancelled instead of dropped. Until they come
     * near a tablet again, the events of the tools are ignored.
     *
     * What's pressed in the pads is released too.
     *
     * Louvre calls it when the session is disabled (e.g. switching to another TTY).
     */
    void cancel() noexcept;

    /**
     * @brief Notifies that a device was plugged in, ignored if it isn't a tablet or a pad.
     *
     * @note Called by the input backend.
     */
    void devicePlugged(const std::shared_ptr<CZInputDevice> &device) noexcept;

    /**
     * @brief Notifies that a tablet or a pad was unplugged.
     *
     * Its tools are moved away from it as with cancel(), and those without a serial number are destroyed.
     * Pads are released and destroyed.
     *
     * @note Called by the input backend.
     */
    void deviceUnplugged(const std::shared_ptr<CZInputDevice> &device) noexcept;

    /** @name Virtual Methods */
///@{

    /**
     * @brief The output a tablet covers.
     *
     * Called each time a tool comes near the tablet, and used until it's moved away.
     *
     * The default implementation returns the output the device is part of, if known (see CZInputDevice::outputName),
     * otherwise the one the cursor is on.
     *
     * @return The output or `nullptr` if there's none.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp outputFor
     */
    virtual LOutput *outputFor(const CZInputDevice &device) const noexcept;

    /**
     * @brief Converts a point of the tablet to compositor-global coordinates.
     *
     * Not used for tools that move like a mouse, see LTabletTool::isRelative().
     *
     * @param tool The tool, near its tablet.
     * @param tabletPos The point, in the range [0, 1] in both axes.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp toGlobal
     */
    virtual SkPoint toGlobal(const LTabletTool &tool, SkPoint tabletPos) const noexcept;

    /**
     * @brief The pressure everything gets for the one a tool measured, both in the range [0, 1].
     *
     * Override it to change how firmly the user has to press, e.g. with a curve. It should keep 0 and 1 where they are.
     *
     * The default implementation returns the same pressure.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp pressureFor
     */
    virtual Float32 pressureFor(const CZTabletTool &tool, Float32 pressure) const noexcept;

    /**
     * @brief Whether a surface gets pointer events from a tool, even if its client supports tablets.
     *
     * Asked when the tool moves over the surface with nothing pressed. Override it to return `true` where the
     * compositor handles the pointer itself, e.g. over its own decorations.
     *
     * The default implementation returns `true` if the pointer is in use (e.g. a button is pressed, or a toplevel is
     * being moved), or if the session is locked.
     *
     * @param tool The tool, over the surface.
     * @param surface The surface under the tool, never `nullptr`.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp emulatesPointer
     */
    virtual bool emulatesPointer(LTabletTool &tool, LSurface *surface);

    /**
     * @brief A client requests to set the cursor shown while a tool is over it, or to hide it.
     *
     * @param tool The tool.
     * @param source The cursor, also returned by LTabletTool::cursorSource().
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp setCursorRequest
     */
    virtual void setCursorRequest(LTabletTool &tool, std::shared_ptr<LCursorSource> source) noexcept;

    /**
     * @brief A tool came near its tablet or was moved away from it.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp toolProximityEvent
     */
    virtual void toolProximityEvent(LTabletTool &tool, const CZTabletToolProximityEvent &event);

    /**
     * @brief A tool moved or any other of its axes changed (e.g. its pressure).
     *
     * CZTabletToolMoveEvent::pos is LTabletTool::globalPos().
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp toolMoveEvent
     */
    virtual void toolMoveEvent(LTabletTool &tool, const CZTabletToolMoveEvent &event);

    /**
     * @brief The tip of a tool touched its tablet or was lifted.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp toolTipEvent
     */
    virtual void toolTipEvent(LTabletTool &tool, const CZTabletToolTipEvent &event);

    /**
     * @brief A button of a tool was pressed or released.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp toolButtonEvent
     */
    virtual void toolButtonEvent(LTabletTool &tool, const CZTabletToolButtonEvent &event);

    /**
     * @brief The keyboard focus changed.
     *
     * Called after LKeyboard::focusChanged(), and also when a pad is plugged in.
     *
     * The default implementation sets it as the focus of every pad. Override it to choose another surface for some of
     * them, e.g. to keep a remote tied to an app while typing in another.
     *
     * @see LTabletPad::setFocus()
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp keyboardFocusChanged
     */
    virtual void keyboardFocusChanged();

    /**
     * @brief A button of a pad was pressed or released.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp padButtonEvent
     */
    virtual void padButtonEvent(LTabletPad &pad, const CZTabletPadButtonEvent &event);

    /**
     * @brief A ring of a pad was touched, or the finger was lifted from it.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp padRingEvent
     */
    virtual void padRingEvent(LTabletPad &pad, const CZTabletPadRingEvent &event);

    /**
     * @brief A strip of a pad was touched, or the finger was lifted from it.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp padStripEvent
     */
    virtual void padStripEvent(LTabletPad &pad, const CZTabletPadStripEvent &event);

    /**
     * @brief A dial of a pad was turned.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp padDialEvent
     */
    virtual void padDialEvent(LTabletPad &pad, const CZTabletPadDialEvent &event);

    /**
     * @brief A group of a pad switched to another mode, already returned by LTabletPad::mode().
     *
     * If a button did it, its padButtonEvent() comes next.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp padModeEvent
     */
    virtual void padModeEvent(LTabletPad &pad, const CZTabletPadModeEvent &event);

    /**
     * @brief A client describes what it does with a control of a pad.
     *
     * E.g. to show it to the user when the mode changes. Clients do it when they get the focus of the pad, when its
     * mode changes and when they change the action.
     *
     * The default implementation does nothing.
     *
     * #### Default Implementation
     * @snippet LTabletDefault.cpp padFeedbackRequest
     */
    virtual void padFeedbackRequest(LTabletPad &pad, const LTabletPad::Feedback &feedback);

///@}

    /** @brief Updates the state of the tool or pad that generated the event and calls its virtual method. */
    bool event(const CZEvent &e) noexcept override;

private:
    friend class Protocols::Tablet::RTabletSeat;
    friend class Protocols::Tablet::RTabletTool;
    friend class Protocols::Tablet::RTablet;
    void toolEvent(const CZInputEvent &event) noexcept;
    void leaveProximity(LTabletTool &tool) noexcept;
    void padEvent(const CZTabletPadEvent &event) noexcept;
    void releasePad(LTabletPad &pad) noexcept;
    void pairPads() noexcept;
    std::vector<LTabletTool*> m_tools;
    std::vector<LTabletPad*> m_pads;
    std::vector<std::shared_ptr<CZInputDevice>> m_devices;
    std::vector<Protocols::Tablet::RTabletSeat*> m_seatRes;
    std::vector<Protocols::Tablet::RTablet*> m_tabletRes;
};

#endif // LTABLET_H
