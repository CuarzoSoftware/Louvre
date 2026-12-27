#ifndef GTABLETMANAGER_H
#define GTABLETMANAGER_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::Tablet::GTabletManager final : public LResource
{
public:

    /******************** REQUESTS ********************/

    static void get_tablet_seat(wl_client *client, wl_resource *resource, UInt32 id, wl_resource *seat);
    static void destroy(wl_client *client, wl_resource *resource);

private:
    LGLOBAL_INTERFACE
    GTabletManager(wl_client *client, Int32 version, UInt32 id);
    ~GTabletManager() noexcept;
};

#endif // GTABLETMANAGER_H
