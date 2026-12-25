#include <CZ/Louvre/Protocols/AppMenu/appmenu.h>
#include <CZ/Louvre/Protocols/AppMenu/RAppMenu.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>

using namespace CZ::Protocols::AppMenu;

static const struct org_kde_kwin_appmenu_interface imp
{
    .set_address = &RAppMenu::set_address,
    .release = &RAppMenu::release
};

RAppMenu::RAppMenu
    (
        Wayland::RWlSurface *surfaceRes,
        UInt32 id,
        Int32 version
    ) noexcept
    :LResource
    (
        surfaceRes->client(),
        &org_kde_kwin_appmenu_interface,
        version,
        id,
        &imp
    ),
    m_surfaceRes(surfaceRes)
{}

RAppMenu::~RAppMenu() noexcept
{
    // Clients may replace it before releasing it: only the last one that set an address counts
    if (surfaceRes() && surfaceRes()->appMenuRes() == this)
    {
        surfaceRes()->m_appMenuRes.reset();
        surfaceRes()->surface()->imp()->setAppMenu({});
    }
}

/******************** REQUESTS ********************/

void RAppMenu::set_address(wl_client */*client*/, wl_resource *resource, const char *serviceName, const char *objectPath)
{
    auto &res { *static_cast<RAppMenu*>(wl_resource_get_user_data(resource)) };

    if (!res.surfaceRes())
        return;

    res.surfaceRes()->m_appMenuRes.reset(&res);
    res.surfaceRes()->surface()->imp()->setAppMenu({ serviceName, objectPath });
}

void RAppMenu::release(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}
