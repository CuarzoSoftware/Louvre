#include <CZ/Core/CZCore.h>
#include <CZ/Louvre/Protocols/Wayland/RKeyboard.h>
#include <CZ/Louvre/Protocols/Wayland/RDataDevice.h>
#include <CZ/Louvre/Protocols/Wayland/RDataOffer.h>
#include <CZ/Louvre/Protocols/Wayland/GSeat.h>
#include <CZ/Louvre/Private/LSeatPrivate.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/Private/LKeyboardPrivate.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>
#include <CZ/Louvre/Seat/LClipboard.h>
#include <CZ/Louvre/Seat/LTablet.h>
#include <CZ/Louvre/Seat/LTextInput.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethodKeyboardGrab.h>
#include <CZ/Louvre/Protocols/VirtualKeyboard/RVirtualKeyboard.h>
#include <CZ/Louvre/LObject.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Seat/LDND.h>
#include <CZ/Louvre/LClient.h>
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/CZKeymap.h>
#include <CZ/Core/CZTime.h>
#include <cassert>
#include <algorithm>

using namespace CZ::Protocols::Wayland;

LKeyboard::LKeyboard(const void *params) noexcept : LFactoryObject(FactoryObjectType), LPRIVATE_INIT_UNIQUE(LKeyboard)
{
    assert(params != nullptr && "Invalid parameter passed to LKeyboard constructor.");
    LKeyboard **ptr { (LKeyboard**) params };
    assert(*ptr == nullptr && *ptr == seat()->keyboard() && "Only a single LKeyboard instance can exist.");
    *ptr = this;

    log = LLog.newWithContext("LKeyboard");

    auto core { CZCore::Get() };
    core->onKeymapChanged.subscribe(this, [](){

        auto core { CZCore::Get() };

        if (auto keymap = core->keymap())
        {
            const auto format { keymap ? WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 : WL_KEYBOARD_KEYMAP_FORMAT_NO_KEYMAP };
            const auto fd { keymap ? keymap->fd() : -1 };
            const auto size { keymap ? keymap->size() : 0 };

            for (auto client : compositor()->clients())
                for (auto gSeat : client->seatGlobals())
                    for (auto rKeyboard : gSeat->keyboardRes())
                    {
                        rKeyboard->m_virtualKeymap = 0;
                        rKeyboard->keymap(format, fd, size);
                    }

            if (auto *grab { seat()->textInput() ? seat()->textInput()->inputMethodGrab() : nullptr })
                grab->keymap();
        }
    });

    imp()->focus.setOnDestroyCallback([this](auto)
    {
        imp()->virtualKeys.clear();

        if (seat()->textInput())
            seat()->textInput()->focusDestroyed();

        focusChanged();

        if (seat()->tablet())
            seat()->tablet()->keyboardFocusChanged();
    });
}

LKeyboard::~LKeyboard() noexcept
{
    notifyDestruction();
}

void LKeyboard::setGrab(LSurface *surface) noexcept
{
    if (imp()->grab == surface)
        return;

    // Where the focus was before the first grab (a chain of popups grabs one after another)
    if (!surface)
        imp()->focusBeforeGrab.reset();
    else if (!imp()->grab && imp()->focus != surface)
        imp()->focusBeforeGrab.reset(imp()->focus);

    if (imp()->focus == surface)
        imp()->focus.reset();

    imp()->grab.reset();
    setFocus(surface);
    imp()->grab.reset(surface);
}

LSurface *LKeyboard::grab() const noexcept
{
    return imp()->grab;
}

std::shared_ptr<CZKeymap> LKeyboard::keymap() const noexcept
{
    return CZCore::Get()->keymap();
}

bool LKeyboard::setKeymap(const char *rules, const char *model, const char *layout, const char *variant, const char *options) noexcept
{    
    xkb_rule_names names {
        .rules = rules,
        .model = model,
        .layout = layout,
        .variant = variant,
        .options = options
    };

    auto keymap { CZKeymap::MakeServer(names) };

    if (!keymap)
    {
        log(CZError, CZLN, "Failed to create keymap");
        return false;
    }

    CZCore::Get()->setKeymap(keymap);
    return true;
}

LSurface *LKeyboard::focus() const noexcept
{
    return imp()->focus;
}

void LKeyboard::setFocus(LSurface *surface)
{
    if (imp()->grab)
        return;

    // Subsurfaces never get it, their closest ancestor that isn't one does (like other compositors).
    // Clients expect it: e.g. Chrome's omnibox suggestions are a subsurface, if clicking one moved the
    // focus there the omnibox would lose it and close them before the click is handled.
    while (surface && surface->subsurface() && surface->parent())
        surface = surface->parent();

    CZWeak<LSurface> prev { focus() };

    if (surface)
    {
        if (focus() == surface)
            return;

        if (focus())
        {
            CZKeyboardLeaveEvent leaveEvent;

            for (auto gSeat : focus()->client()->seatGlobals())
                for (auto rKeyboard : gSeat->keyboardRes())
                    rKeyboard->leave(leaveEvent, focus()->surfaceResource());
        }

        const bool clientChanged { !seat()->clipboard()->m_dataOffer || seat()->clipboard()->m_dataOffer->client() != surface->client()};

        if (clientChanged && seat()->clipboard()->m_dataOffer && seat()->clipboard()->m_dataOffer->dataDeviceRes())
            seat()->clipboard()->m_dataOffer->dataDeviceRes()->selection(nullptr);

        imp()->focus.reset();

        // Pack currently pressed keys
        wl_array keys;
        wl_array_init(&keys);

        for (UInt32 key : keymap()->pressedKeys())
            if (!imp()->grabbedKeys.contains(key) && !imp()->orphanKeys.contains(key)) // Their release may not be sent
                *(UInt32*)wl_array_add(&keys, sizeof(UInt32)) = key;

        CZKeyboardEnterEvent enterEvent;
        CZKeyboardModifiersEvent modifiersEvent {};
        modifiersEvent.modifiers = keymap()->modifiers();

        bool selectionSent { false };

        for (auto gSeat : surface->client()->seatGlobals())
        {
            if (clientChanged && !selectionSent && gSeat->dataDeviceRes())
            {
                gSeat->dataDeviceRes()->createOffer(RDataSource::Clipboard);
                selectionSent = true;
            }

            for (auto rKeyboard : gSeat->keyboardRes())
            {
                imp()->focus.reset(surface);
                rKeyboard->useSeatKeymap();
                rKeyboard->enter(enterEvent, surface->surfaceResource(), &keys);
                rKeyboard->modifiers(modifiersEvent);
            }
        }

        wl_array_release(&keys);
    }
    else
    {
        // Remove focus from current surface
        if (focus())
        {
            CZKeyboardLeaveEvent leaveEvent;

            for (auto gSeat : focus()->client()->seatGlobals())
                for (auto rKeyboard : gSeat->keyboardRes())
                    rKeyboard->leave(leaveEvent, focus()->surfaceResource());
        }

        if (seat()->clipboard()->m_dataOffer && seat()->clipboard()->m_dataOffer->dataDeviceRes())
            seat()->clipboard()->m_dataOffer->dataDeviceRes()->selection(nullptr);

        imp()->focus.reset();
    }

    if (prev.get() != focus())
    {
        imp()->virtualKeys.clear();

        // First, so that the previous text field is gone in focusChanged()
        if (seat()->textInput())
            seat()->textInput()->syncFocus();

        focusChanged();

        if (seat()->tablet())
            seat()->tablet()->keyboardFocusChanged();
    }
}

void LKeyboard::sendKeyEvent(const CZKeyboardKeyEvent &event) noexcept
{
    if (imp()->keyToInputMethod(event) || !focus())
        return;

    CZKeyboardModifiersEvent modifiersEvent {};
    modifiersEvent.modifiers = keymap()->modifiers();

    for (auto *gSeat : focus()->client()->seatGlobals())
    {
        for (auto *rKeyboard : gSeat->keyboardRes())
        {
            rKeyboard->useSeatKeymap();
            rKeyboard->key(event);

            if (rKeyboard->lastSentModifiers() != modifiersEvent.modifiers)
                rKeyboard->modifiers(modifiersEvent);
        }
    }
}

bool LKeyboard::LKeyboardPrivate::keyToInputMethod(const CZKeyboardKeyEvent &event) noexcept
{
    auto *grab { seat()->textInput() ? seat()->textInput()->grab() : nullptr };
    const auto &modifiers { seat()->keyboard()->keymap()->modifiers() };

    if (orphanKeys.erase(event.code) != 0 && !event.isPressed)
    {
        grab ? grab->modifiers(modifiers) : syncModifiers();
        return true;
    }

    if (event.isPressed)
    {
        if (!grab)
        {
            grabbedKeys.erase(event.code);
            return false;
        }

        grabbedKeys.emplace(event.code);
        grab->key(event);
        grab->modifiers(modifiers);
        return true;
    }

    // Its press was for the focus, or the input method had it
    const bool grabbed { grabbedKeys.erase(event.code) != 0 };

    if (grab)
    {
        if (grabbed)
            grab->key(event);

        grab->modifiers(modifiers);
        return grabbed;
    }

    // The input method left with the key pressed: the focus gets the release if it was given the press back
    return grabbed && virtualKeys.erase(event.code) == 0;
}

void LKeyboard::LKeyboardPrivate::inputMethodChanged() noexcept
{
    if (grabbedKeys.empty())
        return;

    CZKeyboardModifiersEvent modifiers {};

    if (const auto keymap { seat()->keyboard()->keymap() })
    {
        modifiers.modifiers.locked = keymap->modifiers().locked;
        modifiers.modifiers.group = keymap->modifiers().group;
    }

    for (UInt32 code : grabbedKeys)
    {
        orphanKeys.emplace(code);

        // The focus was given it back: for it, it's released now
        if (virtualKeys.erase(code) == 0 || !focus)
            continue;

        CZKeyboardKeyEvent event {};
        event.code = code;
        event.isPressed = false;

        for (auto *gSeat : focus->client()->seatGlobals())
            for (auto *rKeyboard : gSeat->keyboardRes())
            {
                rKeyboard->key(event);
                rKeyboard->modifiers(modifiers);
            }
    }

    grabbedKeys.clear();
}

void LKeyboard::LKeyboardPrivate::syncModifiers() noexcept
{
    if (!focus || !seat()->keyboard()->keymap())
        return;

    CZKeyboardModifiersEvent event {};
    event.modifiers = seat()->keyboard()->keymap()->modifiers();

    for (auto *gSeat : focus->client()->seatGlobals())
        for (auto *rKeyboard : gSeat->keyboardRes())
            if (rKeyboard->lastSentModifiers() != event.modifiers)
            {
                rKeyboard->useSeatKeymap();
                rKeyboard->modifiers(event);
            }
}

// While locked only the lock screen's own ones work, e.g. its on-screen keyboard
static bool VirtualKeyboardAllowed(const VirtualKeyboard::RVirtualKeyboard &keyboard) noexcept
{
    return sessionLockManager()->state() == LSessionLockManager::Unlocked || sessionLockManager()->client() == keyboard.client();
}

// The keys an input method gives back are for the focus, those of other clients (e.g. an on-screen keyboard) are typed
static bool FromInputMethod(const VirtualKeyboard::RVirtualKeyboard &keyboard) noexcept
{
    const auto methods { seat()->textInput() ? seat()->textInput()->inputMethods() : std::vector<LClient*>() };
    return std::find(methods.begin(), methods.end(), keyboard.client()) != methods.end();
}

// It may still send some after its turn
static bool FromWaitingInputMethod(const VirtualKeyboard::RVirtualKeyboard &keyboard) noexcept
{
    return FromInputMethod(keyboard) && seat()->textInput()->inputMethod() != keyboard.client();
}

void LKeyboard::LKeyboardPrivate::virtualKey(const VirtualKeyboard::RVirtualKeyboard &keyboard, UInt32 ms, UInt32 code, bool pressed) noexcept
{
    if (!VirtualKeyboardAllowed(keyboard) || (pressed && FromWaitingInputMethod(keyboard)))
        return;

    CZKeyboardKeyEvent event {};
    event.ms = ms;
    event.us = UInt64(ms) * 1000;
    event.code = code;
    event.isPressed = pressed;

    // From another client (e.g. an on-screen keyboard): the input method gets it as any other key, if it can understand it
    if (auto *textInput { seat()->textInput() }; textInput && textInput->grab() &&
        !FromInputMethod(keyboard) && keyboard.hasSeatKeymap())
    {
        textInput->grab()->key(event);
        return;
    }

    if (!focus)
        return;

    if (pressed)
        virtualKeys.emplace(code);
    else if (virtualKeys.erase(code) == 0)
        return; // It didn't get the press

    for (auto *gSeat : focus->client()->seatGlobals())
        for (auto *rKeyboard : gSeat->keyboardRes())
        {
            rKeyboard->useVirtualKeymap(keyboard);
            rKeyboard->key(event);
        }
}

void LKeyboard::LKeyboardPrivate::virtualModifiers(const VirtualKeyboard::RVirtualKeyboard &keyboard, const CZKeyModifiers &modifiers) noexcept
{
    if (!VirtualKeyboardAllowed(keyboard) || FromWaitingInputMethod(keyboard))
        return;

    if (auto *textInput { seat()->textInput() }; textInput && textInput->grab() &&
        !FromInputMethod(keyboard) && keyboard.hasSeatKeymap())
    {
        textInput->grab()->modifiers(modifiers);
        return;
    }

    if (!focus)
        return;

    CZKeyboardModifiersEvent event {};
    event.modifiers = modifiers;

    for (auto *gSeat : focus->client()->seatGlobals())
        for (auto *rKeyboard : gSeat->keyboardRes())
        {
            rKeyboard->useVirtualKeymap(keyboard);
            rKeyboard->modifiers(event);
        }
}

xkb_keysym_t LKeyboard::keySymbol(UInt32 keyCode) noexcept
{
    if (!keymap())
        return keyCode;

    return xkb_state_key_get_one_sym(keymap()->state(), keyCode+8);
}

bool LKeyboard::isModActive(const char *name, xkb_state_component type) const noexcept
{
    if (!keymap())
        return false;

    return xkb_state_mod_name_is_active(keymap()->state(), name, type) == 1;
}

bool LKeyboard::isKeyCodePressed(UInt32 keyCode) const noexcept
{
    if (!keymap())
        return false;

    return keymap()->pressedKeys().contains(keyCode);
}

bool LKeyboard::isKeySymbolPressed(xkb_keysym_t keySymbol) const noexcept
{
    if (keymap())
        for (UInt32 key : keymap()->pressedKeys())
            if (xkb_state_key_get_one_sym(keymap()->state(), key + 8) == keySymbol)
                return true;

    return false;
}

// Since 4

Int32 LKeyboard::repeatRate() const noexcept
{
    return imp()->repeatRate;
}

Int32 LKeyboard::repeatDelay() const noexcept
{
    return imp()->repeatDelay;
}

void LKeyboard::setRepeatInfo(Int32 rate, Int32 msDelay) noexcept
{
    imp()->repeatRate = rate < 0 ? 0 : rate;
    imp()->repeatDelay = msDelay < 0 ? 0 : msDelay;

    for (auto client : compositor()->clients())
        for (auto gSeat : client->seatGlobals())
            for (auto rKeyboard : gSeat->keyboardRes())
                rKeyboard->repeatInfo(rate, msDelay);

    if (auto *grab { seat()->textInput() ? seat()->textInput()->inputMethodGrab() : nullptr })
        grab->repeatInfo();
}
