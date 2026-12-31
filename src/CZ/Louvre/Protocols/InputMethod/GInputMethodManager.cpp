#include <CZ/Louvre/Protocols/InputMethod/input-method-unstable-v2.h>
#include <CZ/Louvre/Protocols/InputMethod/GInputMethodManager.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethod.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::InputMethod;

static const struct zwp_input_method_manager_v2_interface imp
{
    .get_input_method = &GInputMethodManager::get_input_method,
    .destroy = &GInputMethodManager::destroy
};

LGLOBAL_INTERFACE_IMP(GInputMethodManager, LOUVRE_INPUT_METHOD_MANAGER_VERSION, zwp_input_method_manager_v2_interface)

bool GInputMethodManager::Probe(CZWeak<LGlobal> **slot) noexcept
{
    if (compositor()->wellKnownGlobals.InputMethodManager)
    {
        LLog(CZError, CZLN, "Failed to create {} global (already created)", Interface()->name);
        return false;
    }

    *slot = &compositor()->wellKnownGlobals.InputMethodManager;
    return true;
}

GInputMethodManager::GInputMethodManager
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
    this->client()->imp()->inputMethodManagerGlobals.emplace_back(this);
}

GInputMethodManager::~GInputMethodManager() noexcept
{
    CZVectorUtils::RemoveOneUnordered(client()->imp()->inputMethodManagerGlobals, this);
}

/******************** REQUESTS ********************/

void GInputMethodManager::get_input_method(wl_client */*client*/, wl_resource *resource, wl_resource */*seat*/, UInt32 id)
{
    // There's a single seat
    new RInputMethod(static_cast<GInputMethodManager*>(wl_resource_get_user_data(resource)), id);
}

void GInputMethodManager::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}
