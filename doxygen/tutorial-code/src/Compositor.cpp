#include "BackgroundBlur.h"
#include "CaptureManager.h"
#include "Client.h"
#include "Compositor.h"
#include "Keyboard.h"
#include "LayerRole.h"
#include "Output.h"
#include "Pointer.h"
#include "PopupRole.h"
#include "Seat.h"
#include "Surface.h"
#include "ToplevelRole.h"
#include "Touch.h"
#include <CZ/Louvre/LGlobal.h>
#include <CZ/Louvre/LLauncher.h>
#include <CZ/Louvre/Protocols/AppMenu/GAppMenuManager.h>
#include <CZ/Louvre/Roles/LLayerRole.h>

void Compositor::initialized() noexcept
{
    // The shapes the apps can give to the blur behind them
    LBackgroundBlur::MaskCaps.set(LBackgroundBlur::RoundRectMaskCap | LBackgroundBlur::SVGPathMaskCap);

    // Before the screens are turned on, since they draw it
    scene = std::make_unique<Scene>();

    // Loads the cursors, and turns on the screens, one next to the other
    LCompositor::initialized();

    initMenus();

    // The desktop, the top bar and the dock are apps
    LLauncher::launch("cz-desk");
    LLauncher::launch("cz-firmament");
    LLauncher::launch("cz-shelf");
}

void Compositor::initMenus()
{
    // Null without a D-Bus session
    m_heaven = HNCompositor::GetOrMake();

    if (!m_heaven)
        return;

    // An app has menus: find which client it is, to know its name on D-Bus
    m_heaven->onClientRegistered.subscribe(this, [this](const char *privateHandle, const char *dbusId) {
        for (LClient *client : clients())
            if (client->privateHandle() == privateHandle)
                static_cast<Client*>(client)->dbusId = dbusId;

        updateMenus();
    });

    // The apps that don't use Heaven can publish theirs with the KDE protocol, if the top bar can read them
    m_heaven->onBarProtocolsChanged.subscribe(this, [this] {
        if (m_heaven->barProtocols().has(HNMenuProtocol::DBusMenu) && !wellKnownGlobals.AppMenuManager)
            createGlobal<Protocols::AppMenu::GAppMenuManager>();
    });

    // The Window menu, which the top bar adds to every app
    const auto active = [this] { return static_cast<ToplevelRole*>(seat()->activeToplevel()); };

    m_heaven->onCloseActiveClient.subscribe(this, [active] {
        if (active()) active()->close();
    });
    m_heaven->onToggleActiveClientMinimized.subscribe(this, [active] {
        if (active()) active()->setMinimized(true);
    });
    m_heaven->onToggleActiveClientMaximized.subscribe(this, [active] {
        if (active()) active()->setMaximized(!active()->isMaximized());
    });
    m_heaven->onToggleActiveClientFullscreen.subscribe(this, [active] {
        if (active()) active()->setFullscreen(!active()->isFullscreen());
    });
}

void Compositor::updateMenus()
{
    if (!m_heaven)
        return;

    LToplevelRole *window { seat()->activeToplevel() };
    LClient *app { window ? window->client() : nullptr };

    // No active window: the desktop's
    for (LSurface *surface : surfaces())
        if (!app && IsDesktop(surface))
            app = surface->client();

    if (!app)
    {
        m_heaven->setActiveClient("");
        return;
    }

    // Where its menus are, if it uses the KDE protocol. A dialog shows the ones of its window
    HNDBusMenuAddress dbusMenu;

    for (LSurface *surface { window ? window->surface() : nullptr }; surface && dbusMenu.empty(); surface = surface->parent())
        dbusMenu = { surface->appMenu().serviceName, surface->appMenu().objectPath };

    // The top bar uses the rest to find the name of the apps without menus
    pid_t pid { 0 };
    uid_t uid { 0 };
    gid_t gid { 0 };
    app->credentials(&pid, &uid, &gid);
    m_heaven->setActiveClient(static_cast<Client*>(app)->dbusId, pid, uid, gid, window ? window->appId() : "", "", dbusMenu);
}

bool Compositor::IsDesktop(LSurface *surface)
{
    while (surface && surface->parent())
        surface = surface->parent();

    return surface && surface->layerRole() && surface->layerRole()->scope() == "cz-desk";
}

LFactoryObject *Compositor::createObjectRequest(LFactoryObject::Type type, const void *params)
{
    switch (type)
    {
    case LFactoryObject::Type::LClient:
        return new Client(params);
    case LFactoryObject::Type::LSurface:
        return new Surface(params);
    case LFactoryObject::Type::LToplevelRole:
        return new ToplevelRole(params);
    case LFactoryObject::Type::LSeat:
        return new Seat(params);
    case LFactoryObject::Type::LKeyboard:
        return new Keyboard(params);
    case LFactoryObject::Type::LPointer:
        return new Pointer(params);
    case LFactoryObject::Type::LTouch:
        return new Touch(params);
    case LFactoryObject::Type::LLayerRole:
        return new LayerRole(params);
    case LFactoryObject::Type::LPopupRole:
        return new PopupRole(params);
    case LFactoryObject::Type::LOutput:
        return new Output(params);
    case LFactoryObject::Type::LBackgroundBlur:
        return new BackgroundBlur(params);
    case LFactoryObject::Type::LImageCaptureManager:
        return new CaptureManager(params);
    default:
        // Louvre creates its own class
        return nullptr;
    }
}
