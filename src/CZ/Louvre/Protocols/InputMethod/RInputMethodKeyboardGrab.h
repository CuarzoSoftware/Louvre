#ifndef RINPUTMETHODKEYBOARDGRAB_H
#define RINPUTMETHODKEYBOARDGRAB_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZKeyModifiers.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::InputMethod::RInputMethodKeyboardGrab final : public LResource
{
public:

    /******************** REQUESTS ********************/

    static void release(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    void keymap() noexcept;
    void repeatInfo() noexcept;
    void key(const CZKeyboardKeyEvent &event) noexcept;
    void modifiers(const CZKeyModifiers &modifiers) noexcept; // Only if they changed

private:
    friend class RInputMethod;
    RInputMethodKeyboardGrab(RInputMethod *inputMethod, UInt32 id) noexcept;
    ~RInputMethodKeyboardGrab() noexcept;
    void sendModifiers() noexcept;
    CZKeyModifiers m_modifiers {};
};

#endif // RINPUTMETHODKEYBOARDGRAB_H
