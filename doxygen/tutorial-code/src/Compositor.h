#pragma once

#include "Scene.h"
#include <CZ/Heaven/Compositor/HNCompositor.h>
#include <CZ/Louvre/LCompositor.h>
#include <memory>

using namespace CZ;
using namespace CZ::HNCompositorAPI;

class Compositor final : public LCompositor
{
public:
    void initialized() noexcept override;
    LFactoryObject *createObjectRequest(LFactoryObject::Type type, const void *params) override;

    // What the screens show
    std::unique_ptr<Scene> scene;

    // Tells the top bar whose menus to show: the ones of the active window, or of the desktop
    void updateMenus();

    // Whether it's the desktop (cz-desk), or one of its menus
    static bool IsDesktop(LSurface *surface);

private:
    void initMenus();

    std::shared_ptr<HNCompositor> m_heaven;
};
