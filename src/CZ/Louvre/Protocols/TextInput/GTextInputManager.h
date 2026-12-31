#ifndef GTEXTINPUTMANAGER_H
#define GTEXTINPUTMANAGER_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::TextInput::GTextInputManager final : public LResource
{
public:

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);
    static void get_text_input(wl_client *client, wl_resource *resource, UInt32 id, wl_resource *seat);

private:
    LGLOBAL_INTERFACE
    GTextInputManager(wl_client *client, Int32 version, UInt32 id);
    ~GTextInputManager() noexcept;
};

#endif // GTEXTINPUTMANAGER_H
