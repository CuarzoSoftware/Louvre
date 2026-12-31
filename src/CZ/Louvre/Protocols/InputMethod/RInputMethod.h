#ifndef RINPUTMETHOD_H
#define RINPUTMETHOD_H

#include <CZ/Louvre/Seat/LTextInput.h>
#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>
#include <vector>

class CZ::Protocols::InputMethod::RInputMethod final : public LResource
{
public:

    /// In a text field, also told to the client
    bool active() const noexcept { return m_active; }
    const std::vector<RInputPopupSurface*> &popups() const noexcept { return m_popups; }
    RInputMethodKeyboardGrab *grab() const noexcept { return m_grab; }

    /******************** REQUESTS ********************/

    static void commit_string(wl_client *client, wl_resource *resource, const char *text);
    static void set_preedit_string(wl_client *client, wl_resource *resource, const char *text, Int32 begin, Int32 end);
    static void delete_surrounding_text(wl_client *client, wl_resource *resource, UInt32 before, UInt32 after);
    static void commit(wl_client *client, wl_resource *resource, UInt32 serial);
    static void get_input_popup_surface(wl_client *client, wl_resource *resource, UInt32 id, wl_resource *surface);
    static void grab_keyboard(wl_client *client, wl_resource *resource, UInt32 id);
    static void destroy(wl_client *client, wl_resource *resource);

    /******************** EVENTS ********************/

    void activate(const LTextInput::State &state) noexcept;
    void deactivate() noexcept;
    void stateChanged(const LTextInput::State &state, CZBitset<LTextInput::Changes> changes) noexcept;
    void unavailable() noexcept;

private:
    friend class GInputMethodManager;
    friend class RInputPopupSurface;
    friend class RInputMethodKeyboardGrab;
    RInputMethod(GInputMethodManager *manager, UInt32 id) noexcept;
    ~RInputMethod() noexcept;
    bool current() const noexcept; // It's the one in use
    void done() noexcept;
    void surroundingText(const LTextInput::State &state) noexcept;
    void contentType(const LTextInput::State &state) noexcept;

    CZWeak<LTextInput> m_textInput;
    std::vector<RInputPopupSurface*> m_popups;
    CZWeak<RInputMethodKeyboardGrab> m_grab;
    LTextInput::Edit m_pending;
    UInt32 m_doneCount { 0 };
    UInt32 m_activationDone { 0 }; // m_doneCount when it was last activated
    bool m_active { false };
};

#endif // RINPUTMETHOD_H
