#ifndef GINPUTMETHODMANAGER_H
#define GINPUTMETHODMANAGER_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::InputMethod::GInputMethodManager final : public LResource
{
public:

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);
    static void get_input_method(wl_client *client, wl_resource *resource, wl_resource *seat, UInt32 id);

private:
    LGLOBAL_INTERFACE
    GInputMethodManager(wl_client *client, Int32 version, UInt32 id);
    ~GInputMethodManager() noexcept;
};

#endif // GINPUTMETHODMANAGER_H
