#include <CZ/Louvre/Protocols/VirtualKeyboard/virtual-keyboard-unstable-v1.h>
#include <CZ/Louvre/Protocols/VirtualKeyboard/GVirtualKeyboardManager.h>
#include <CZ/Louvre/Protocols/VirtualKeyboard/RVirtualKeyboard.h>
#include <CZ/Louvre/Private/LKeyboardPrivate.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/LLog.h>
#include <CZ/Core/CZKeymap.h>
#include <CZ/Core/CZTime.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

using namespace CZ;
using namespace CZ::Protocols::VirtualKeyboard;

static const struct zwp_virtual_keyboard_v1_interface imp
{
    .keymap = &RVirtualKeyboard::keymap,
    .key = &RVirtualKeyboard::key,
    .modifiers = &RVirtualKeyboard::modifiers,
    .destroy = &RVirtualKeyboard::destroy
};

static constexpr UInt32 MaxKeymapSize { 4 * 1024 * 1024 };

static RVirtualKeyboard &Get(wl_resource *resource) noexcept
{
    return *static_cast<RVirtualKeyboard*>(wl_resource_get_user_data(resource));
}

// Never mapped: the client could shrink the file meanwhile, which kills whoever reads the map
static std::string ReadKeymap(int fd, size_t size) noexcept
{
    std::string text(size, '\0');
    size_t count { 0 };

    while (count < size)
    {
        const ssize_t n { pread(fd, text.data() + count, size - count, count) };

        if (n <= 0)
            break;

        count += n;
    }

    // Some clients count the null terminator
    text.resize(strnlen(text.data(), count));
    return text;
}

RVirtualKeyboard::RVirtualKeyboard(GVirtualKeyboardManager *manager, UInt32 id) noexcept :
    LResource(
        manager->client(),
        &zwp_virtual_keyboard_v1_interface,
        manager->version(),
        id,
        &imp)
{}

RVirtualKeyboard::~RVirtualKeyboard() noexcept
{
    // Nothing stays pressed
    if (LKeyboard *keyboard { seat() ? seat()->keyboard() : nullptr }; keyboard && m_fd != -1)
    {
        for (UInt32 code : m_pressed)
            keyboard->imp()->virtualKey(*this, CZTime::Ms(), code, false);

        if (!(m_modifiers == CZKeyModifiers {}))
            keyboard->imp()->virtualModifiers(*this, {});
    }

    if (m_fd != -1)
        close(m_fd);
}

bool RVirtualKeyboard::hasSeatKeymap() const noexcept
{
    const auto keymap { seat()->keyboard()->keymap() };

    if (!keymap)
        return false;

    static std::weak_ptr<CZKeymap> cached;
    static std::string text;

    if (cached.lock() != keymap)
    {
        cached = keymap;
        text = ReadKeymap(keymap->fd(), keymap->size());
    }

    return m_keymap == text;
}

/******************** REQUESTS ********************/

void RVirtualKeyboard::keymap(wl_client */*client*/, wl_resource *resource, UInt32 format, Int32 fd, UInt32 size)
{
    static UInt64 lastId { 0 };
    auto &res { Get(resource) };

    if (format != WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1 || size == 0 || size > MaxKeymapSize)
    {
        close(fd);
        LLog(CZWarning, CZLN, "Ignoring a virtual keyboard keymap with an invalid format or size");
        return;
    }

    std::string text { ReadKeymap(fd, size) };
    close(fd);

    if (res.m_fd != -1 && text == res.m_keymap)
        return;

    // A copy, read only for the clients that get it
    const int copy { memfd_create("louvre-virtual-keymap", MFD_CLOEXEC | MFD_ALLOW_SEALING) };

    if (copy == -1)
        return;

    // Null terminated, but the terminator isn't counted by clients that take it as a string
    if (write(copy, text.c_str(), text.size() + 1) != ssize_t(text.size() + 1))
    {
        close(copy);
        return;
    }

    fcntl(copy, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_GROW | F_SEAL_WRITE | F_SEAL_SEAL);

    if (!CZKeymap::MakeClient(copy, text.size() + 1))
    {
        close(copy);
        LLog(CZWarning, CZLN, "Ignoring an invalid virtual keyboard keymap");
        return;
    }

    if (res.m_fd != -1)
        close(res.m_fd);

    res.m_fd = copy;
    res.m_keymap = std::move(text);
    res.m_keymapId = ++lastId;
}

void RVirtualKeyboard::key(wl_client */*client*/, wl_resource *resource, UInt32 time, UInt32 key, UInt32 state)
{
    auto &res { Get(resource) };

    if (res.m_fd == -1)
    {
        res.postError(ZWP_VIRTUAL_KEYBOARD_V1_ERROR_NO_KEYMAP, "No keymap was set.");
        return;
    }

    const bool pressed { state != WL_KEYBOARD_KEY_STATE_RELEASED };

    if (pressed)
        res.m_pressed.emplace(key);
    else
        res.m_pressed.erase(key);

    seat()->keyboard()->imp()->virtualKey(res, time, key, pressed);
}

void RVirtualKeyboard::modifiers(wl_client */*client*/, wl_resource *resource, UInt32 depressed, UInt32 latched, UInt32 locked, UInt32 group)
{
    auto &res { Get(resource) };

    if (res.m_fd == -1)
    {
        res.postError(ZWP_VIRTUAL_KEYBOARD_V1_ERROR_NO_KEYMAP, "No keymap was set.");
        return;
    }

    res.m_modifiers = { depressed, latched, locked, group };
    seat()->keyboard()->imp()->virtualModifiers(res, res.m_modifiers);
}

void RVirtualKeyboard::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}
