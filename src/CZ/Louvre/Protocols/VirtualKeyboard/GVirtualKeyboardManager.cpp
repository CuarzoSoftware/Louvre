#include <CZ/Louvre/Protocols/VirtualKeyboard/virtual-keyboard-unstable-v1.h>
#include <CZ/Louvre/Protocols/VirtualKeyboard/GVirtualKeyboardManager.h>
#include <CZ/Louvre/Protocols/VirtualKeyboard/RVirtualKeyboard.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::VirtualKeyboard;

static const struct zwp_virtual_keyboard_manager_v1_interface imp
{
    .create_virtual_keyboard = &GVirtualKeyboardManager::create_virtual_keyboard
};

LGLOBAL_INTERFACE_IMP(GVirtualKeyboardManager, LOUVRE_VIRTUAL_KEYBOARD_MANAGER_VERSION, zwp_virtual_keyboard_manager_v1_interface)

bool GVirtualKeyboardManager::Probe(CZWeak<LGlobal> **slot) noexcept
{
    if (compositor()->wellKnownGlobals.VirtualKeyboardManager)
    {
        LLog(CZError, CZLN, "Failed to create {} global (already created)", Interface()->name);
        return false;
    }

    *slot = &compositor()->wellKnownGlobals.VirtualKeyboardManager;
    return true;
}

GVirtualKeyboardManager::GVirtualKeyboardManager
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
    this->client()->imp()->virtualKeyboardManagerGlobals.emplace_back(this);
}

GVirtualKeyboardManager::~GVirtualKeyboardManager() noexcept
{
    CZVectorUtils::RemoveOneUnordered(client()->imp()->virtualKeyboardManagerGlobals, this);
}

/******************** REQUESTS ********************/

void GVirtualKeyboardManager::create_virtual_keyboard(wl_client */*client*/, wl_resource *resource, wl_resource */*seat*/, UInt32 id)
{
    // There's a single seat
    new RVirtualKeyboard(static_cast<GVirtualKeyboardManager*>(wl_resource_get_user_data(resource)), id);
}
