#pragma once

#include "MinimizeAnimation.h"
#include <CZ/Louvre/Roles/LToplevelRole.h>

using namespace CZ;

class ToplevelRole final : public LToplevelRole
{
public:
    using LToplevelRole::LToplevelRole;

    // Brings the window to the front, and gives it the keyboard
    void activate();

    void setMaximized(bool maximized);
    void setFullscreen(bool fullscreen, LOutput *output = nullptr);

    // To the given screen, keeping its state
    void moveToOutput(LOutput *output);

    // Restores a maximized window that's being dragged, under the pointer or finger
    void restoreDragged(SkIPoint point);

    // The window at the given point, or the one the popup there belongs to. It may be null
    static ToplevelRole *At(SkIPoint point);

    // Maximized or in fullscreen
    bool fillsScreen() const noexcept { return isMaximized() || isFullscreen(); }

    // 0 if the app draws its own title bar, or in fullscreen
    int titleBarHeight() const;

    // Below the title bar
    SkIPoint rolePos() const override;

    // Where the window goes in the given state, and the size of its content
    SkIRect targetRect(CZBitset<CZWindowState> state) const;

    // What the apps ask for
    void configureRequest() override;
    void setMaximizedRequest() override               { setMaximized(true); }
    void unsetMaximizedRequest() override             { setMaximized(false); }
    void setFullscreenRequest(LOutput *out) override  { setFullscreen(true, out); }
    void unsetFullscreenRequest() override            { setFullscreen(false); }
    void activateRequest() override                   { activate(); }
    void startResizeRequest(const CZEvent &event, CZBitset<CZEdge> edges) override;

    // What the apps did
    void stateChanged(CZBitset<Changes> changes, const State &prev) override;
    void minimizedChanged() override;

    MinimizeAnimation minimizeAnimation { *this };

private:
    void changeState(CZWindowState flag, bool on, LOutput *output);
};
