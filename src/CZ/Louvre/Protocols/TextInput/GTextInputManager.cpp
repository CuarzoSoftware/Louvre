#include <CZ/Louvre/Protocols/TextInput/text-input-unstable-v3.h>
#include <CZ/Louvre/Protocols/TextInput/GTextInputManager.h>
#include <CZ/Louvre/Protocols/TextInput/RTextInput.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::TextInput;

static const struct zwp_text_input_manager_v3_interface imp
{
    .destroy = &GTextInputManager::destroy,
    .get_text_input = &GTextInputManager::get_text_input
};

LGLOBAL_INTERFACE_IMP(GTextInputManager, LOUVRE_TEXT_INPUT_MANAGER_VERSION, zwp_text_input_manager_v3_interface)

bool GTextInputManager::Probe(CZWeak<LGlobal> **slot) noexcept
{
    if (compositor()->wellKnownGlobals.TextInputManager)
    {
        LLog(CZError, CZLN, "Failed to create {} global (already created)", Interface()->name);
        return false;
    }

    *slot = &compositor()->wellKnownGlobals.TextInputManager;
    return true;
}

GTextInputManager::GTextInputManager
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
    this->client()->imp()->textInputManagerGlobals.emplace_back(this);
}

GTextInputManager::~GTextInputManager() noexcept
{
    CZVectorUtils::RemoveOneUnordered(client()->imp()->textInputManagerGlobals, this);
}

/******************** REQUESTS ********************/

void GTextInputManager::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

void GTextInputManager::get_text_input(wl_client */*client*/, wl_resource *resource, UInt32 id, wl_resource */*seat*/)
{
    // There's a single seat
    new RTextInput(static_cast<GTextInputManager*>(wl_resource_get_user_data(resource)), id);
}
