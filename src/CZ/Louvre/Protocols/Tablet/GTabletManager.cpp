#include <CZ/Louvre/Protocols/Tablet/tablet-v2.h>
#include <CZ/Louvre/Protocols/Tablet/GTabletManager.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletSeat.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::Tablet;

static const struct zwp_tablet_manager_v2_interface imp
{
    .get_tablet_seat = &GTabletManager::get_tablet_seat,
    .destroy = &GTabletManager::destroy
};

LGLOBAL_INTERFACE_IMP(GTabletManager, LOUVRE_TABLET_MANAGER_VERSION, zwp_tablet_manager_v2_interface)

bool GTabletManager::Probe(CZWeak<LGlobal> **slot) noexcept
{
    if (compositor()->wellKnownGlobals.TabletManager)
    {
        LLog(CZError, CZLN, "Failed to create {} global (already created)", Interface()->name);
        return false;
    }

    *slot = &compositor()->wellKnownGlobals.TabletManager;
    return true;
}

GTabletManager::GTabletManager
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
    this->client()->imp()->tabletManagerGlobals.emplace_back(this);
}

GTabletManager::~GTabletManager() noexcept
{
    CZVectorUtils::RemoveOneUnordered(client()->imp()->tabletManagerGlobals, this);
}

/******************** REQUESTS ********************/

void GTabletManager::get_tablet_seat(wl_client */*client*/, wl_resource *resource, UInt32 id, wl_resource */*seat*/)
{
    // There's a single seat
    new RTabletSeat(static_cast<GTabletManager*>(wl_resource_get_user_data(resource)), id);
}

void GTabletManager::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}
