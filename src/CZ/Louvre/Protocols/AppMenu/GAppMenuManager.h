#ifndef CZ_GAPPMENUMANAGER_H
#define CZ_GAPPMENUMANAGER_H

#include <CZ/Louvre/LResource.h>

class CZ::Protocols::AppMenu::GAppMenuManager final : public LResource
{
public:
    static void create(wl_client *client, wl_resource *resource, UInt32 id, wl_resource *surface);

private:
    LGLOBAL_INTERFACE
    GAppMenuManager(wl_client *client, Int32 version, UInt32 id);
    ~GAppMenuManager() noexcept;
};

#endif // CZ_GAPPMENUMANAGER_H
