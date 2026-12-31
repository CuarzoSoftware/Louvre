#ifndef LTEXTINPUT_H
#define LTEXTINPUT_H

#include <CZ/Louvre/LFactoryObject.h>
#include <CZ/Core/CZBitset.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/skia/core/SkRect.h>
#include <string>
#include <vector>

/**
 * @brief The text field being edited, and the input method that writes in it
 *
 * @anchor ltextinput_detailed
 *
 * Clients tell the compositor about the text field the user is editing with the
 * [Text Input](https://wayland.app/protocols/text-input-unstable-v3) protocol: where its cursor is, the text around
 * it and what it's for. This class gives access to it, see active() and state(), and allows inserting text there, see
 * apply().
 *
 * There's a single instance of LTextInput, which can be accessed from LSeat::textInput().
 *
 * #### Focus
 * It follows the keyboard: only the client with LKeyboard::focus() can have an active field. No field is ever active
 * while the session is locked, so that input methods don't get what's typed in the lock screen.
 *
 * #### Input methods
 * An input method (e.g. IBus or Fcitx) is a client that turns keys into text, for languages with more characters than
 * keys. It uses the [Input Method](https://wayland.app/protocols/input-method-unstable-v2) protocol:
 *
 * - It's told about the active field, and what it writes goes there. There's a single one in use at a time, see
 *   inputMethod(). Others may wait for their turn, e.g. a picker of emojis shown with a shortcut, see setInputMethod().
 * - It may grab the keyboard while there's an active field, see keyboardGrabbed(). LKeyboard::sendKeyEvent() then sends
 *   the keys to it instead of to the focused surface. Keys handled by the compositor before calling that method (e.g.
 *   its shortcuts) never reach it.
 * - It gives back the keys it doesn't use with the
 *   [Virtual Keyboard](https://wayland.app/protocols/virtual-keyboard-unstable-v1) protocol. Those go directly to the
 *   focused surface, without calling LKeyboard::keyEvent().
 * - It shows its candidates in surfaces with the LInputPopupRole, placed next to the cursor.
 *
 * All of this works without overriding anything.
 *
 * @warning These protocols let a client read and write what the user types in others. Use LCompositor::globalsFilter()
 *          to limit which ones can use them.
 */
class CZ::LTextInput : public LFactoryObject
{
public:

    static constexpr LFactoryObject::Type FactoryObjectType = LFactoryObject::Type::LTextInput;

    /** @brief How a text field behaves, see State::hints. */
    enum Hint : UInt32
    {
        Completion            = 1 << 0,  ///< Words can be completed.
        Spellcheck            = 1 << 1,  ///< Words can be corrected.
        AutoCapitalization    = 1 << 2,  ///< Sentences start with an uppercase letter.
        Lowercase             = 1 << 3,  ///< Lowercase letters are preferred.
        Uppercase             = 1 << 4,  ///< Uppercase letters are preferred.
        Titlecase             = 1 << 5,  ///< Written as a title.
        HiddenText            = 1 << 6,  ///< The characters aren't shown.
        SensitiveData         = 1 << 7,  ///< What's typed shouldn't be stored.
        Latin                 = 1 << 8,  ///< Only Latin characters.
        Multiline             = 1 << 9,  ///< It has more than one line.
        OnScreenInputProvided = 1 << 10, ///< The client already shows a way to fill it on screen.
        NoEmoji               = 1 << 11, ///< Emojis are better not offered.
        PreeditShown          = 1 << 12  ///< The client shows the text being composed.
    };

    /** @brief What a text field is for, see State::purpose. */
    enum Purpose : UInt32
    {
        Normal   = 0,  ///< Any text.
        Alpha    = 1,  ///< Letters.
        Digits   = 2,  ///< Digits.
        Number   = 3,  ///< A number, with its sign and decimals.
        Phone    = 4,  ///< A phone number.
        URL      = 5,  ///< An address of the web.
        Email    = 6,  ///< An email address.
        Name     = 7,  ///< The name of a person.
        Password = 8,  ///< A password.
        Pin      = 9,  ///< A numeric password.
        Date     = 10, ///< A date.
        Time     = 11, ///< A time.
        DateTime = 12, ///< A date and a time.
        Terminal = 13  ///< A terminal.
    };

    /** @brief State of a text field. Text is UTF-8, and positions are in bytes. */
    struct State
    {
        std::string surroundingText;     ///< The text around the cursor, without the one being composed.
        UInt32 cursor { 0 };             ///< Position of the cursor in surroundingText.
        UInt32 anchor { 0 };             ///< The other end of the selection, equal to cursor if there's none.
        bool hasSurroundingText { false }; ///< Whether the client tells the text above.
        bool changedByInputMethod { true }; ///< Whether the last change was made by an apply().
        CZBitset<Hint> hints;            ///< How it behaves.
        Purpose purpose { Normal };      ///< What it's for.
        SkIRect cursorRect { 0, 0, 0, 0 }; ///< Where the cursor is, relative to the surface. See LTextInput::cursorRect().
        bool hasCursorRect { false };    ///< Whether the client tells the rect above.
        bool canSubmit { false };        ///< Whether it accepts Edit::submit.
    };

    /** @brief Changes of the State, see stateChanged(). */
    enum Changes : UInt32
    {
        SurroundingTextChanged = 1 << 0, ///< The text, the cursor or the selection.
        ContentTypeChanged     = 1 << 1, ///< The hints or the purpose.
        CursorRectChanged      = 1 << 2, ///< The rect of the cursor.
        ActionsChanged         = 1 << 3  ///< State::canSubmit.
    };

    /**
     * @brief A change to the text of a field, see apply().
     *
     * The client applies it in this order: removes the text being composed, deletes the text around the cursor, inserts
     * the new one and shows the one being composed.
     */
    struct Edit
    {
        std::string commit;       ///< Text to insert (UTF-8, up to 4000 bytes).
        std::string preedit;      ///< Text being composed: shown, but not part of the text yet. Empty for none.
        Int32 preeditBegin { 0 }; ///< Start of the cursor or selection in it, in bytes. -1 in both to hide it.
        Int32 preeditEnd { 0 };   ///< End of the cursor or selection in it.
        UInt32 deleteBefore { 0 }; ///< Bytes to delete before the cursor.
        UInt32 deleteAfter { 0 }; ///< Bytes to delete after the cursor.
        bool submit { false };    ///< Submits the field, as pressing Return does (only if State::canSubmit).
    };

    /** @brief What to do with a new input method, see inputMethodRequest(). */
    enum InputMethodUse
    {
        Reject, ///< It's told that it isn't available.
        Wait,   ///< It's only used while chosen with setInputMethod().
        Use     ///< It's the default one from now on.
    };

    /**
     * @brief Constructor of the LTextInput class.
     *
     * @param params Internal parameters provided in LCompositor::createObjectRequest().
     */
    LTextInput(const void *params) noexcept;

    /**
     * @brief Destructor of the LTextInput class.
     *
     * Invoked after LCompositor::onAnticipatedObjectDestruction().
     */
    ~LTextInput() noexcept;

    /** @brief Whether a text field is being edited, in the surface() with keyboard focus. */
    bool active() const noexcept { return m_active; }

    /** @brief The surface of the active() field, `nullptr` if there's none. */
    LSurface *surface() const noexcept;

    /** @brief State of the active() field. The default one if there's none. */
    const State &state() const noexcept;

    /**
     * @brief Where the cursor of the active() field is, in compositor coordinates.
     *
     * If the client doesn't tell it, the bottom left corner of the surface(). Empty if no field is active.
     */
    SkIRect cursorRect() const noexcept;

    /**
     * @brief Changes the text of the active() field.
     *
     * It's what the input method uses. Compositors can call it too, e.g. to insert an emoji. Any text being composed is
     * replaced, so pass it again to keep it.
     *
     * @return `false` if no field is active.
     */
    bool apply(const Edit &edit) noexcept;

    /** @brief The client of the input method in use, `nullptr` if there's none. */
    LClient *inputMethod() const noexcept;

    /** @brief The clients of all the accepted input methods, including those waiting. See inputMethodRequest(). */
    std::vector<LClient*> inputMethods() const noexcept;

    /**
     * @brief Changes the input method in use.
     *
     * The previous one is told that no text field is active, and the new one about the active() one, if any. A text
     * being composed becomes definitive. The default one is back when the new one leaves.
     *
     * @param client One of inputMethods(), or `nullptr` for the default one (the last accepted with
     *               @ref InputMethodUse "Use", if any).
     * @return `false` if the client has no accepted input method.
     */
    bool setInputMethod(LClient *client) noexcept;

    /** @brief Whether the input method gets the keys instead of the focused surface. */
    bool keyboardGrabbed() const noexcept;

    /**
     * @brief Disconnects the input method in use, which is told that it's no longer available.
     *
     * Another one can then take its place.
     */
    void dismissInputMethod() noexcept;

    /** @brief The popups of the input method. They're only mapped while a field is active(). */
    std::vector<LInputPopupRole*> popups() const noexcept;

///@name Virtual Methods
///@{

    /**
     * @brief Notifies a change of active().
     *
     * Moving from a field to another of the same client may not trigger it.
     *
     * #### Default Implementation
     * @snippet LTextInputDefault.cpp activeChanged
     */
    virtual void activeChanged();

    /**
     * @brief Notifies a change in the state() of the active() field.
     *
     * #### Default Implementation
     * @snippet LTextInputDefault.cpp stateChanged
     */
    virtual void stateChanged(CZBitset<Changes> changes);

    /**
     * @brief A client asks to be an input method.
     *
     * By default only one is accepted at a time (see also dismissInputMethod()).
     *
     * #### Default Implementation
     * @snippet LTextInputDefault.cpp inputMethodRequest
     */
    virtual InputMethodUse inputMethodRequest(LClient *client);

    /**
     * @brief The client of the active() field asks to show or hide the on-screen keyboard, or similar.
     *
     * #### Default Implementation
     * @snippet LTextInputDefault.cpp inputPanelRequest
     */
    virtual void inputPanelRequest(bool show);

///@}

private:
    friend class LKeyboard;
    friend class LSurface;
    friend class LSurfacePrivate;
    friend class LSessionLockManager;
    friend class LInputPopupRole;
    friend class Protocols::SessionLock::RSessionLock;
    friend class Protocols::TextInput::RTextInput;
    friend class Protocols::InputMethod::RInputMethod;

    void syncFocus() noexcept;        // With the keyboard's and the session lock
    void focusDestroyed() noexcept;
    void surfaceCommitted(LSurface &surface) noexcept;
    void setCurrent(Protocols::TextInput::RTextInput *res, bool reset) noexcept;
    void currentChanged(CZBitset<Changes> changes) noexcept;
    void updatePopups() noexcept;
    void useMethod(Protocols::InputMethod::RInputMethod *method) noexcept;
    bool addMethod(Protocols::InputMethod::RInputMethod *method) noexcept;
    void removeMethod(Protocols::InputMethod::RInputMethod *method) noexcept;
    Protocols::InputMethod::RInputMethodKeyboardGrab *inputMethodGrab() const noexcept; // Also while not active
    Protocols::InputMethod::RInputMethodKeyboardGrab *grab() const noexcept;            // The one that gets the keys

    bool m_active { false };
    CZWeak<LSurface> m_focus;
    CZWeak<Protocols::TextInput::RTextInput> m_current; // The enabled one, in m_focus
    CZWeak<Protocols::InputMethod::RInputMethod> m_method;        // In use
    std::vector<Protocols::InputMethod::RInputMethod*> m_methods; // All the accepted ones
    std::vector<Protocols::InputMethod::RInputMethod*> m_waiting; // Those of them only used while chosen
    std::string m_preedit;                                        // Being composed in m_current
    std::vector<Protocols::TextInput::RTextInput*> m_resources; // Of all clients
};

#endif // LTEXTINPUT_H
