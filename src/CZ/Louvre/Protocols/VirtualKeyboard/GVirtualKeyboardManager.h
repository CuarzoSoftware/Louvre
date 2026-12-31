#ifndef GVIRTUALKEYBOARDMANAGER_H
#define GVIRTUALKEYBOARDMANAGER_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::VirtualKeyboard::GVirtualKeyboardManager final : public LResource
{
public:

    /******************** REQUESTS ********************/

    static void create_virtual_keyboard(wl_client *client, wl_resource *resource, wl_resource *seat, UInt32 id);

private:
    LGLOBAL_INTERFACE
    GVirtualKeyboardManager(wl_client *client, Int32 version, UInt32 id);
    ~GVirtualKeyboardManager() noexcept;
};

#endif // GVIRTUALKEYBOARDMANAGER_H
