#pragma once

#include <CZ/AK/Nodes/AKImage.h>
#include <CZ/Core/CZLinearAnimation.h>

using namespace CZ;

class ToplevelRole;

// A picture of a window that shrinks into the dock, or grows from it
class MinimizeAnimation
{
public:
    MinimizeAnimation(ToplevelRole &window);

    // The window was minimized or restored
    void start();

    // Takes the picture, if start() needs one. Before a frame is drawn
    void prepare();

    bool running() const noexcept { return m_animation.isRunning(); }

private:
    // Where the dock shows the window
    SkRect dockRect() const;
    void update(float progress);

    ToplevelRole &m_window;
    AKImage m_picture;
    SkRect m_rect;
    bool m_pending { false };
    CZLinearAnimation m_animation;
};
