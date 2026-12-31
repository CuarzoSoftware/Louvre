#ifndef RTEXTINPUT_H
#define RTEXTINPUT_H

#include <CZ/Louvre/Seat/LTextInput.h>
#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>
#include <optional>

class CZ::Protocols::TextInput::RTextInput final : public LResource
{
public:

    const LTextInput::State &state() const noexcept { return m_state; }

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);
    static void enable(wl_client *client, wl_resource *resource);
    static void disable(wl_client *client, wl_resource *resource);
    static void set_surrounding_text(wl_client *client, wl_resource *resource, const char *text, Int32 cursor, Int32 anchor);
    static void set_text_change_cause(wl_client *client, wl_resource *resource, UInt32 cause);
    static void set_content_type(wl_client *client, wl_resource *resource, UInt32 hint, UInt32 purpose);
    static void set_cursor_rectangle(wl_client *client, wl_resource *resource, Int32 x, Int32 y, Int32 width, Int32 height);
    static void commit(wl_client *client, wl_resource *resource);

#if LOUVRE_TEXT_INPUT_MANAGER_VERSION >= 2
    static void set_available_actions(wl_client *client, wl_resource *resource, wl_array *actions);
    static void show_input_panel(wl_client *client, wl_resource *resource);
    static void hide_input_panel(wl_client *client, wl_resource *resource);
#endif

    /******************** EVENTS ********************/

    void enter(LSurface &surface) noexcept;
    void leave(LSurface *surface) noexcept; // nullptr if it was destroyed
    void apply(const LTextInput::Edit &edit) noexcept;

private:
    friend class GTextInputManager;
    friend class CZ::LTextInput;
    RTextInput(GTextInputManager *manager, UInt32 id) noexcept;
    ~RTextInput() noexcept;
    void applyCommit() noexcept;
    void surfaceCommitted() noexcept;

    // Sent since the last commit
    struct Pending
    {
        struct Surrounding { std::string text; UInt32 cursor, anchor; };
        std::optional<bool> enabled;
        std::optional<Surrounding> surrounding;
        std::optional<std::pair<UInt32, UInt32>> contentType; // Hints, purpose
        std::optional<SkIRect> cursorRect;
        std::optional<bool> canSubmit;
        bool inputMethodCause { true };
    };

    CZWeak<LTextInput> m_textInput;
    Pending m_pending;
    LTextInput::State m_state;
    std::optional<SkIRect> m_committedRect; // Applied with the next commit of the surface (since 2)
    UInt32 m_commits { 0 };
    bool m_entered { false };
    bool m_enabled { false };
};

#endif // RTEXTINPUT_H
