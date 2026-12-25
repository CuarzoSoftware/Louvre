#include <CZ/Louvre/Protocols/AppMenu/appmenu.h>
#include <CZ/Louvre/Protocols/AppMenu/GAppMenuManager.h>
#include <CZ/Louvre/Protocols/AppMenu/RAppMenu.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ::Protocols::AppMenu;

static const struct org_kde_kwin_appmenu_manager_interface imp
{
    .create = &GAppMenuManager::create
};

LGLOBAL_INTERFACE_IMP(GAppMenuManager, LOUVRE_APP_MENU_MANAGER_VERSION, org_kde_kwin_appmenu_manager_interface)

bool GAppMenuManager::Probe(CZWeak<LGlobal> **slot) noexcept
{
    if (compositor()->wellKnownGlobals.AppMenuManager)
    {
        LLog(CZError, CZLN, "Failed to create {} global (already created)", Interface()->name);
        return false;
    }

    *slot = &compositor()->wellKnownGlobals.AppMenuManager;
    return true;
}

GAppMenuManager::GAppMenuManager
    (
        wl_client *client,
        Int32 version,
        UInt32 id
    )
    :LResource
    (
        client,
        Interface(),
        version,
        id,
        &imp
    )
{
    this->client()->imp()->appMenuManagerGlobals.emplace_back(this);
}

GAppMenuManager::~GAppMenuManager() noexcept
{
    CZVectorUtils::RemoveOneUnordered(client()->imp()->appMenuManagerGlobals, this);
}

/******************** REQUESTS ********************/

void GAppMenuManager::create(wl_client */*client*/, wl_resource *resource, UInt32 id, wl_resource *surface)
{
    new RAppMenu(static_cast<Wayland::RWlSurface*>(wl_resource_get_user_data(surface)), id, wl_resource_get_version(resource));
}
