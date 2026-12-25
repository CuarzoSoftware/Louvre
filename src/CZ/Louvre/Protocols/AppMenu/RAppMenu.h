#ifndef CZ_RAPPMENU_H
#define CZ_RAPPMENU_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::AppMenu::RAppMenu final : public LResource
{
public:
    Wayland::RWlSurface *surfaceRes() const noexcept { return m_surfaceRes; }

    /******************** REQUESTS ********************/

    static void set_address(wl_client *client, wl_resource *resource, const char *serviceName, const char *objectPath);
    static void release(wl_client *client, wl_resource *resource);

private:
    friend class GAppMenuManager;
    RAppMenu(Wayland::RWlSurface *surfaceRes, UInt32 id, Int32 version) noexcept;
    ~RAppMenu() noexcept;
    CZWeak<Wayland::RWlSurface> m_surfaceRes;
};

#endif // CZ_RAPPMENU_H
