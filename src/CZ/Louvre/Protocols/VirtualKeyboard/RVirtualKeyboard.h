#ifndef RVIRTUALKEYBOARD_H
#define RVIRTUALKEYBOARD_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZKeyModifiers.h>
#include <string>
#include <unordered_set>

class CZ::Protocols::VirtualKeyboard::RVirtualKeyboard final : public LResource
{
public:

    /// Whether its keymap is the same as the seat's
    bool hasSeatKeymap() const noexcept;

    /// Identifies its keymap, never 0
    UInt64 keymapId() const noexcept { return m_keymapId; }
    int keymapFd() const noexcept { return m_fd; }
    UInt32 keymapSize() const noexcept { return m_keymap.size(); }

    /******************** REQUESTS ********************/

    static void keymap(wl_client *client, wl_resource *resource, UInt32 format, Int32 fd, UInt32 size);
    static void key(wl_client *client, wl_resource *resource, UInt32 time, UInt32 key, UInt32 state);
    static void modifiers(wl_client *client, wl_resource *resource, UInt32 depressed, UInt32 latched, UInt32 locked, UInt32 group);
    static void destroy(wl_client *client, wl_resource *resource);

private:
    friend class GVirtualKeyboardManager;
    RVirtualKeyboard(GVirtualKeyboardManager *manager, UInt32 id) noexcept;
    ~RVirtualKeyboard() noexcept;
    std::string m_keymap;
    std::unordered_set<UInt32> m_pressed;
    CZKeyModifiers m_modifiers {};
    UInt64 m_keymapId { 0 };
    int m_fd { -1 };
};

#endif // RVIRTUALKEYBOARD_H
