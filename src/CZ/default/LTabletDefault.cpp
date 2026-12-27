#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LTabletTool.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Louvre/Seat/LTouch.h>
#include <CZ/Louvre/Seat/LDND.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/Seat/LPointer.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Roles/LToplevelRole.h>
#include <CZ/Louvre/Cursor/LCursorSource.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/Events/CZTabletPadButtonEvent.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>
#include <CZ/Core/Events/CZTabletPadModeEvent.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <CZ/Core/Events/CZTabletToolButtonEvent.h>
#include <CZ/Core/Events/CZTabletToolMoveEvent.h>
#include <CZ/Core/Events/CZTabletToolProximityEvent.h>
#include <CZ/Core/Events/CZTabletToolTipEvent.h>
#include <linux/input-event-codes.h>
#include <algorithm>

using namespace CZ;

//! [outputFor]
LOutput *LTablet::outputFor(const CZInputDevice &device) const noexcept
{
    if (!device.outputName.empty())
        for (LOutput *output : compositor()->outputs())
            if (output->name() == device.outputName)
                return output;

    return cursor()->output();
}
//! [outputFor]

//! [toGlobal]
SkPoint LTablet::toGlobal(const LTabletTool &tool, SkPoint tabletPos) const noexcept
{
    LOutput *output { tool.output() };

    if (!output)
        return cursor()->pos();

    SkPoint pos;

    // Part of the screen: rotated with it
    if (!tool.device()->outputName.empty() && output->name() == tool.device()->outputName)
        pos = LTouch::toGlobal(output, tabletPos);
    else
        pos.set(output->pos().x() + tabletPos.x() * output->size().width(),
                output->pos().y() + tabletPos.y() * output->size().height());

    // The right and bottom edges already belong to the outputs beside it
    const SkIRect &rect { output->rect() };
    return { std::clamp(pos.x(), SkScalar(rect.left()), SkScalar(rect.right() - 1)),
             std::clamp(pos.y(), SkScalar(rect.top()), SkScalar(rect.bottom() - 1)) };
}
//! [toGlobal]

//! [pressureFor]
Float32 LTablet::pressureFor(const CZTabletTool &tool, Float32 pressure) const noexcept
{
    CZ_UNUSED(tool)
    return pressure;
}
//! [pressureFor]

//! [emulatesPointer]
bool LTablet::emulatesPointer(LTabletTool &tool, LSurface *surface)
{
    CZ_UNUSED(tool)
    CZ_UNUSED(surface)

    if (sessionLockManager()->state() != LSessionLockManager::Unlocked)
        return true;

    // The pointer is in use
    const LPointer &pointer { *seat()->pointer() };

    if (!pointer.pressedButtons.empty() || pointer.draggingSurface() || seat()->dnd()->dragging())
        return true;

    if (pointer.focus() && pointer.focus()->pointerConstraintEnabled())
        return true;

    return !seat()->toplevelMoveSessions().empty() || !seat()->toplevelResizeSessions().empty();
}
//! [emulatesPointer]

//! [setCursorRequest]
void LTablet::setCursorRequest(LTabletTool &tool, std::shared_ptr<LCursorSource> source) noexcept
{
    /* Allow the client to set the cursor only if the tool is over one of its surfaces */
    if (tool.focus() && tool.focus()->client() == source->client())
        cursor()->setSource(source);
}
//! [setCursorRequest]

//! [toolProximityEvent]
void LTablet::toolProximityEvent(LTabletTool &tool, const CZTabletToolProximityEvent &event)
{
    if (event.in)
    {
        updateToolFocus(tool);

        if (tool.focus())
            tool.moveCursor();
        else
            tool.sendPointerMove(event, true);
    }
    else
    {
        tool.setFocus(nullptr);
        tool.releasePointerButtons(event);
    }
}
//! [toolProximityEvent]

//! [toolMoveEvent]
void LTablet::toolMoveEvent(LTabletTool &tool, const CZTabletToolMoveEvent &event)
{
    const CZWeak<LSurface> prevFocus { tool.focus() };
    updateToolFocus(tool);

    if (tool.focus())
    {
        tool.moveCursor();

        // A new focus got the complete state already
        if (tool.focus() == prevFocus)
            tool.sendMoveEvent(event);
    }
    // The surface it was pressed on is gone: nothing else gets the events until it's released
    else if (tool.isHeld() && !tool.pressesPointer())
        tool.moveCursor();
    else
    {
        // The pointer may be there already, but without focus
        tool.sendPointerMove(event, prevFocus != nullptr);
        tool.sendPointerScroll(event);
    }
}
//! [toolMoveEvent]

//! [toolTipEvent]
void LTablet::toolTipEvent(LTabletTool &tool, const CZTabletToolTipEvent &event)
{
    if (!event.down)
    {
        tool.sendTipEvent(event);
        tool.sendPointerButton(event, BTN_LEFT, false);
        return;
    }

    if (!tool.focus())
    {
        tool.sendPointerButton(event, BTN_LEFT, true);
        return;
    }

    // Most apps close popups when they get keyboard focus, probably because the parent loses it
    const bool isPopup { tool.focus()->popup() || tool.focus()->isSubchildOf(LSurface::Popup) };

    if (!isPopup)
    {
        seat()->keyboard()->setFocus(tool.focus());

        // The focus may have changed within LKeyboard::focusChanged()
        if (!tool.focus())
            return;
    }

    tool.sendTipEvent(event);

    LSurface *surface { tool.focus() };

    if (surface->toplevel() && !surface->toplevel()->isActivated())
        surface->toplevel()->configureState(surface->toplevel()->pendingConfiguration().windowState | CZWinActivated);

    if (!isPopup)
        seat()->dismissPopups();

    if (surface != compositor()->surfaces().back())
        (surface->parent() ? surface->topmostParent() : surface)->raise();
}
//! [toolTipEvent]

//! [toolButtonEvent]
void LTablet::toolButtonEvent(LTabletTool &tool, const CZTabletToolButtonEvent &event)
{
    if (tool.focus())
        tool.sendButtonEvent(event);

    // Also releases that were pressed before the focus changed
    if (!tool.focus() || !event.pressed)
        tool.sendPointerButton(event, LTabletTool::PointerButton(event.button), event.pressed);
}
//! [toolButtonEvent]

//! [keyboardFocusChanged]
void LTablet::keyboardFocusChanged()
{
    for (LTabletPad *pad : pads())
        pad->setFocus(seat()->keyboard()->focus());
}
//! [keyboardFocusChanged]

//! [padButtonEvent]
void LTablet::padButtonEvent(LTabletPad &pad, const CZTabletPadButtonEvent &event)
{
    pad.sendButtonEvent(event);
}
//! [padButtonEvent]

//! [padRingEvent]
void LTablet::padRingEvent(LTabletPad &pad, const CZTabletPadRingEvent &event)
{
    pad.sendRingEvent(event);
}
//! [padRingEvent]

//! [padStripEvent]
void LTablet::padStripEvent(LTabletPad &pad, const CZTabletPadStripEvent &event)
{
    pad.sendStripEvent(event);
}
//! [padStripEvent]

//! [padDialEvent]
void LTablet::padDialEvent(LTabletPad &pad, const CZTabletPadDialEvent &event)
{
    pad.sendDialEvent(event);
}
//! [padDialEvent]

//! [padModeEvent]
void LTablet::padModeEvent(LTabletPad &pad, const CZTabletPadModeEvent &event)
{
    pad.sendModeEvent(event);
}
//! [padModeEvent]

//! [padFeedbackRequest]
void LTablet::padFeedbackRequest(LTabletPad &pad, const LTabletPad::Feedback &feedback)
{
    CZ_UNUSED(pad)
    CZ_UNUSED(feedback)
}
//! [padFeedbackRequest]
