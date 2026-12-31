#include <CZ/Louvre/Protocols/InputMethod/input-method-unstable-v2.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethodKeyboardGrab.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethod.h>
#include <CZ/Louvre/Private/LKeyboardPrivate.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Core/Events/CZKeyboardKeyEvent.h>
#include <CZ/Core/CZKeymap.h>
#include <CZ/Core/CZTime.h>

using namespace CZ;
using namespace CZ::Protocols::InputMethod;

static const struct zwp_input_method_keyboard_grab_v2_interface imp
{
    .release = &RInputMethodKeyboardGrab::release
};

RInputMethodKeyboardGrab::RInputMethodKeyboardGrab(RInputMethod *inputMethod, UInt32 id) noexcept :
    LResource(
        inputMethod->client(),
        &zwp_input_method_keyboard_grab_v2_interface,
        inputMethod->version(),
        id,
        &imp)
{
    // The last one is the one that counts
    inputMethod->m_grab.reset(this);
    repeatInfo();
    keymap();

    // Always told, even if there are none: the client may remember those of its previous grab
    if (seat()->keyboard()->keymap())
    {
        m_modifiers = seat()->keyboard()->keymap()->modifiers();
        sendModifiers();
    }
}

RInputMethodKeyboardGrab::~RInputMethodKeyboardGrab() noexcept
{
    // The keys are for the focus again
    if (seat() && seat()->keyboard())
        seat()->keyboard()->imp()->syncModifiers();
}

/******************** REQUESTS ********************/

void RInputMethodKeyboardGrab::release(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RInputMethodKeyboardGrab::keymap() noexcept
{
    if (const auto keymap { seat()->keyboard()->keymap() })
        zwp_input_method_keyboard_grab_v2_send_keymap(resource(), WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1, keymap->fd(), keymap->size());
}

void RInputMethodKeyboardGrab::repeatInfo() noexcept
{
    zwp_input_method_keyboard_grab_v2_send_repeat_info(resource(),
        seat()->keyboard()->repeatRate(), seat()->keyboard()->repeatDelay());
}

void RInputMethodKeyboardGrab::key(const CZKeyboardKeyEvent &event) noexcept
{
    zwp_input_method_keyboard_grab_v2_send_key(resource(), event.serial, event.ms, event.code, event.isPressed);
}

void RInputMethodKeyboardGrab::modifiers(const CZKeyModifiers &modifiers) noexcept
{
    if (m_modifiers == modifiers)
        return;

    m_modifiers = modifiers;
    sendModifiers();
}

void RInputMethodKeyboardGrab::sendModifiers() noexcept
{
    zwp_input_method_keyboard_grab_v2_send_modifiers(resource(), CZTime::NextSerial(),
        m_modifiers.depressed, m_modifiers.latched, m_modifiers.locked, m_modifiers.group);
}
