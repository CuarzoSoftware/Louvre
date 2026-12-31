# 18. Where to Go Next {#tutorial_18_page}

You have a working desktop. Some ideas to continue, from easier to harder:

| Idea | Where to look |
|---|---|
| Your own keyboard layout and repeat rate | CZ::LKeyboard::setKeymap(), CZ::LKeyboard::setRepeatInfo() |
| Resize windows from the borders of your decorations | `Decoration`, CZ::LToplevelResizeSession |
| Animate maximizing | `MinimizeAnimation` |
| Choose which apps can lock the session | CZ::LSessionLockManager |
| Show an icon while the screen is being shared | CZ::LImageCaptureManager::sessions() |
| Turn off the screens when nobody is there | CZ::LIdleListener |
| Use graphics tablets | CZ::LTablet |
| Show fullscreen games and videos without drawing them | CZ::LOutput::scanout() |
| Snap windows to the sides of the screen | CZ::LToplevelMoveSession, `ToplevelRole::targetRect()` |
| Workspaces | A CZ::AKContainer for each one |

[Crystals](https://github.com/CuarzoSoftware/cz-crystals), the compositor of the Cuarzo desktop, does most
of them. It's built on the same classes as this tutorial, so its code should look familiar.

To write your own apps, panels or docks, follow @ref marco_tutorial_page.
