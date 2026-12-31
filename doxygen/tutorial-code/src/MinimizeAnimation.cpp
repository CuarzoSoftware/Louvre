#include "Compositor.h"
#include "MinimizeAnimation.h"
#include "Surface.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZEase.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/Roles/LForeignToplevelController.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Ream/RSurface.h>

// Room for the title bar and the shadow
static constexpr int Margin { 64 };

static Scene &GetScene()
{
    return *static_cast<Compositor*>(compositor())->scene;
}

MinimizeAnimation::MinimizeAnimation(ToplevelRole &window) : m_window(window)
{
    m_picture.layout().setPositionType(YGPositionTypeAbsolute);
    m_picture.setPassive();
    m_picture.setVisible(false);
    m_picture.setParent(&GetScene().animations);

    m_animation.setDuration(350);
    m_animation.onUpdate.subscribe(&m_picture, [this](CZAnimation *animation) {
        update(animation->value());
    });
    m_animation.onFinish.subscribe(&m_picture, [this](CZAnimation*) {
        m_picture.setVisible(false);
        compositor()->repaintAllOutputs();
    });
}

void MinimizeAnimation::start()
{
    // To restore it, the picture taken when it was minimized is still there
    if (m_window.isMinimized())
        m_pending = true;
    else if (m_picture.image())
        m_animation.reset();

    compositor()->repaintAllOutputs();
}

void MinimizeAnimation::prepare()
{
    if (!m_pending)
        return;

    m_pending = false;

    auto &view { static_cast<Surface*>(m_window.surface())->view };
    const SkIRect rect { SkIRect::MakePtSize(m_window.rolePos(), m_window.surface()->size()).makeOutset(Margin, Margin) };
    const float scale { cursor()->output()->scale() };

    // Another scene with only the window, without its menus and dialogs. Scene::sync() puts it back
    AKContainer root;
    root.layout().setWidth(rect.right());
    root.layout().setHeight(rect.bottom());
    view.children.setVisible(false);
    view.layout().setAnchorNode(&root);
    view.setParent(&root);

    auto scene { AKScene::Make() };
    scene->setRoot(&root);

    auto target { scene->makeTarget() };
    target->surface = RSurface::Make(rect.size(), scale, true);
    target->surface->setGeometry({
        .viewport = SkRect::Make(rect),
        .dst = SkRect::Make(target->surface->image()->size()),
        .transform = CZTransform::Normal});
    target->setBakedNodesScale(scale);
    scene->render(target);

    view.setParent(nullptr);
    view.layout().setAnchorNode(&GetScene().root);
    view.children.setVisible(true);

    m_picture.setImage(target->surface->image());
    m_rect = SkRect::Make(rect);
    m_animation.reset();
}

SkRect MinimizeAnimation::dockRect() const
{
    // The dock is a client that controls the windows of the others
    for (LForeignToplevelController *controller : m_window.foreignControllers())
        if (controller->taskbar() && !controller->taskbarIconRect().isEmpty())
            return SkRect::Make(controller->taskbarIconRect().makeOffset(controller->taskbar()->rolePos()));

    // Without a dock, the bottom of the screen
    const SkRect screen { SkRect::Make(cursor()->output()->rect()) };
    return SkRect::MakeXYWH(screen.centerX(), screen.bottom(), 1.f, 1.f);
}

void MinimizeAnimation::update(float progress)
{
    // 0 is the window, and 1 the dock
    const float t(CZEase::InOutCubic(m_window.isMinimized() ? progress : 1.f - progress));
    const SkRect dock { dockRect() };
    const auto mix = [t](float from, float to) { return from + (to - from) * t; };

    m_picture.layout().setPosition(YGEdgeLeft, mix(m_rect.x(), dock.x()));
    m_picture.layout().setPosition(YGEdgeTop, mix(m_rect.y(), dock.y()));
    m_picture.layout().setWidth(mix(m_rect.width(), dock.width()));
    m_picture.layout().setHeight(mix(m_rect.height(), dock.height()));
    m_picture.setOpacity(1.f - t * t);
    m_picture.setVisible(true);
}
