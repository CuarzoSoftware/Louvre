#ifndef LKEYBOARDPRIVATE_H
#define LKEYBOARDPRIVATE_H

#include <CZ/Louvre/Private/LCompositorPrivate.h>
#include <CZ/Louvre/Private/LSeatPrivate.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Core/Events/CZKeyboardModifiersEvent.h>
#include <CZ/Core/CZKeyModifiers.h>
#include <unordered_set>

using namespace CZ;
using namespace CZ::Protocols;

LPRIVATE_CLASS(LKeyboard)
    CZWeak<LSurface> focus;
    CZWeak<LSurface> grab;
    CZWeak<LSurface> focusBeforeGrab; // Given back when the grabs end (see LSurfacePrivate::setKeyboardGrabToParent())
    std::shared_ptr<CZKeymap> keymap;
    // Keys pressed while an input method had the keyboard (see LTextInput::keyboardGrabbed()), and those sent by virtual
    // keyboards to the focus, both until they're released
    std::unordered_set<UInt32> grabbedKeys, virtualKeys;

    // Those an input method had when another one took its place: no one gets their release
    std::unordered_set<UInt32> orphanKeys;

    /// Hands a key to the input method. False if it's for the focus
    bool keyToInputMethod(const CZKeyboardKeyEvent &event) noexcept;

    /// Another input method (or none) is in use
    void inputMethodChanged() noexcept;

    /// The focus gets the modifiers it doesn't know of (e.g. after a grab)
    void syncModifiers() noexcept;

    void virtualKey(const VirtualKeyboard::RVirtualKeyboard &keyboard, UInt32 ms, UInt32 code, bool pressed) noexcept;
    void virtualModifiers(const VirtualKeyboard::RVirtualKeyboard &keyboard, const CZKeyModifiers &modifiers) noexcept;

    Int32 repeatRate    { 32 };
    Int32 repeatDelay   { 500 };
};

#endif // LKEYBOARDPRIVATE_H
