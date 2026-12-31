#include "Scene.h"
#include "Surface.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZCore.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Seat/LOutput.h>

Scene::Scene()
{
    scene->setRoot(&root);

    // They only hold other nodes: the input goes through them
    for (AKContainer *node : { &desktop, &animations, &dragIcon, &lockScreen })
        node->setPassive();

    // The animations advance with each frame, see Output::paintGL()
    CZCore::Get()->setAnimationInterval(0);
}

void Scene::sync()
{
    for (LSurface *surface : compositor()->surfaces())
        if (surface->toplevel())
            static_cast<ToplevelRole*>(surface->toplevel())->minimizeAnimation.prepare();

    std::vector<AKNode*> windows, icons, locks;

    // From the background to the overlay, and from the bottom to the top
    for (const auto &layer : compositor()->layers())
    {
        for (LSurface *surface : layer)
        {
            // The ones with a parent go inside its view, and Louvre draws the cursor
            if (surface->parent() || surface->cursorRole())
                continue;

            AKNode *view { &static_cast<Surface*>(surface)->view };

            if (surface->dndIcon())
                icons.push_back(view);
            else if (surface->sessionLock())
                locks.push_back(view);
            else
                windows.push_back(view);
        }
    }

    SetChildren(desktop, windows);
    SetChildren(dragIcon, icons);
    SetChildren(lockScreen, locks);

    for (LSurface *surface : compositor()->surfaces())
        static_cast<Surface*>(surface)->view.sync();

    // As big as all the screens together: outside of it there's no input
    SkIRect screens { SkIRect::MakeEmpty() };

    for (LOutput *output : compositor()->outputs())
        screens.join(output->rect());

    root.layout().setWidth(screens.right());
    root.layout().setHeight(screens.bottom());

    // Locked: show nothing but the lock screen
    const bool locked { sessionLockManager()->state() != LSessionLockManager::Unlocked };
    desktop.setVisible(!locked);
    animations.setVisible(!locked);
    dragIcon.setVisible(!locked);
    lockScreen.setVisible(locked);

    // The apps that want to capture the screen wait until it's unlocked
    if (locked)
        captureDialog.setVisible(false);
    else
        captureDialog.sync();
}

void Scene::SetChildren(AKNode &node, const std::vector<AKNode*> &children)
{
    if (node.children() == children)
        return;

    while (!node.children().empty())
        node.children().back()->setParent(nullptr);

    for (AKNode *child : children)
        child->setParent(&node);
}
