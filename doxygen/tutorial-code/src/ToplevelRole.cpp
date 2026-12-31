#include "Decoration.h"
#include "ToplevelRole.h"
#include <CZ/Core/Events/CZEvent.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <algorithm>

void ToplevelRole::activate()
{
    setMinimized(false);
    configureState(pendingConfiguration().windowState | CZWinActivated);
    surface()->raise();
    seat()->keyboard()->setFocus(surface());
}

void ToplevelRole::setMaximized(bool maximized)
{
    changeState(CZWinMaximized, maximized, cursor()->output());
}

void ToplevelRole::setFullscreen(bool fullscreen, LOutput *output)
{
    changeState(CZWinFullscreen, fullscreen, output ? output : cursor()->output());
}

void ToplevelRole::changeState(CZWindowState flag, bool on, LOutput *output)
{
    auto state { pendingConfiguration().windowState };

    if (state.has(flag) == on)
        return;

    // It fills the screen from now on: remember where it was
    if (!state.has(CZWinMaximized | CZWinFullscreen))
    {
        prevRect = SkIRect::MakePtSize(surface()->pos(), windowGeometry().size());
        setExclusiveOutput(output);
    }

    state.setFlag(flag, on);
    configureState(state | CZWinActivated);
    configureSize(targetRect(state).size());
}

void ToplevelRole::moveToOutput(LOutput *output)
{
    if (fillsScreen())
    {
        setExclusiveOutput(output);
        configureSize(targetRect(windowState()).size());
        surface()->setPos(targetRect(windowState()).topLeft());
    }
    else
        surface()->setPos(output->pos() + output->availableGeometry().topLeft() + SkIPoint(80, 80));
}

void ToplevelRole::restoreDragged(SkIPoint point)
{
    if (!pendingConfiguration().windowState.has(CZWinMaximized) || isFullscreen())
        return;

    // The session moves the window relative to where it was when it started: start it again
    const auto event { moveSession().triggeringEvent().copy() };
    moveSession().stop();
    setMaximized(false);

    // Keep the same part of the title bar under the pointer
    const float ratio { float(point.x() - surface()->pos().x()) / std::max(1, windowGeometry().width()) };
    prevRect.offsetTo(point.x() - ratio * prevRect.width(), surface()->pos().y());
    surface()->setPos(prevRect.topLeft());
    moveSession().start(*event, point);
}

ToplevelRole *ToplevelRole::At(SkIPoint point)
{
    if (auto *decoration = Decoration::At(point))
        return decoration->window();

    LSurface *surface { seat()->surfaceAt(point) };

    while (surface && !surface->toplevel())
        surface = surface->parent();

    return surface ? static_cast<ToplevelRole*>(surface->toplevel()) : nullptr;
}

SkIRect ToplevelRole::targetRect(CZBitset<CZWindowState> state) const
{
    const LOutput *output { exclusiveOutput() };

    if (output && state.has(CZWinFullscreen))
        return output->rect();

    if (output && state.has(CZWinMaximized))
    {
        SkIRect rect { output->availableGeometry().makeOffset(output->pos()) };

        if (pendingConfiguration().decorationMode == ServerSide)
            rect.fBottom -= Decoration::TitleBarHeight;

        return rect;
    }

    // Opened filling the screen, so it has no previous size: 0 x 0 lets the app choose
    if (output && prevRect.isEmpty())
        return SkIRect::MakePtSize(output->pos() + SkIPoint(80, 80), {0, 0});

    return prevRect;
}

int ToplevelRole::titleBarHeight() const
{
    return decorationMode() == ServerSide && !isFullscreen() ? Decoration::TitleBarHeight : 0;
}

SkIPoint ToplevelRole::rolePos() const
{
    return LToplevelRole::rolePos() + SkIPoint(0, titleBarHeight());
}

void ToplevelRole::configureRequest()
{
    LToplevelRole::configureRequest();

    // Ignored by the apps that can only draw their own title bar
    configureDecorationMode(ServerSide);
}

void ToplevelRole::stateChanged(CZBitset<Changes> changes, const State &prev)
{
    surface()->repaintOutputs();

    if (!changes.has(StateChanged))
        return;

    const CZBitset<CZWindowState> changed { windowState() ^ prev.windowState };

    if (changed.has(CZWinActivated) && isActivated())
    {
        setMinimized(false);
        surface()->raise();
    }

    if (changed.has(CZWinMaximized | CZWinFullscreen))
    {
        // Unless it's being dragged: it follows the pointer
        if (!moveSession().isActive())
            surface()->setPos(targetRect(windowState()).topLeft());

        if (!fillsScreen())
            setExclusiveOutput(nullptr);
    }
}

void ToplevelRole::minimizedChanged()
{
    // Takes the keyboard from it
    LToplevelRole::minimizedChanged();
    minimizeAnimation.start();
}

void ToplevelRole::startResizeRequest(const CZEvent &event, CZBitset<CZEdge> edges)
{
    if (!fillsScreen())
        LToplevelRole::startResizeRequest(event, edges);
}
