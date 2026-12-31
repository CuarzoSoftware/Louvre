#include <CZ/Louvre/Protocols/InputMethod/input-method-unstable-v2.h>
#include <CZ/Louvre/Protocols/InputMethod/GInputMethodManager.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethod.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethodKeyboardGrab.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputPopupSurface.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>

using namespace CZ;
using namespace CZ::Protocols::InputMethod;

static const struct zwp_input_method_v2_interface imp
{
    .commit_string = &RInputMethod::commit_string,
    .set_preedit_string = &RInputMethod::set_preedit_string,
    .delete_surrounding_text = &RInputMethod::delete_surrounding_text,
    .commit = &RInputMethod::commit,
    .get_input_popup_surface = &RInputMethod::get_input_popup_surface,
    .grab_keyboard = &RInputMethod::grab_keyboard,
    .destroy = &RInputMethod::destroy
};

static RInputMethod &Get(wl_resource *resource) noexcept
{
    return *static_cast<RInputMethod*>(wl_resource_get_user_data(resource));
}

RInputMethod::RInputMethod(GInputMethodManager *manager, UInt32 id) noexcept :
    LResource(
        manager->client(),
        &zwp_input_method_v2_interface,
        manager->version(),
        id,
        &imp),
    m_textInput(seat()->textInput())
{
    if (!m_textInput || !m_textInput->addMethod(this))
        unavailable();
}

RInputMethod::~RInputMethod() noexcept
{
    // Destroyed along with it
    while (!m_popups.empty())
        m_popups.back()->destroy();

    if (m_grab)
        m_grab->destroy();

    m_active = false; // Nothing else is sent

    if (m_textInput)
        m_textInput->removeMethod(this);
}

bool RInputMethod::current() const noexcept
{
    return m_textInput && m_textInput->m_method == this;
}

/******************** REQUESTS ********************/

void RInputMethod::commit_string(wl_client */*client*/, wl_resource *resource, const char *text)
{
    Get(resource).m_pending.commit = text;
}

void RInputMethod::set_preedit_string(wl_client */*client*/, wl_resource *resource, const char *text, Int32 begin, Int32 end)
{
    auto &pending { Get(resource).m_pending };
    pending.preedit = text;
    pending.preeditBegin = begin;
    pending.preeditEnd = end;
}

void RInputMethod::delete_surrounding_text(wl_client */*client*/, wl_resource *resource, UInt32 before, UInt32 after)
{
    auto &pending { Get(resource).m_pending };
    pending.deleteBefore = before;
    pending.deleteAfter = after;
}

void RInputMethod::commit(wl_client */*client*/, wl_resource *resource, UInt32 serial)
{
    auto &res { Get(resource) };
    const LTextInput::Edit edit { std::move(res.m_pending) };
    res.m_pending = {};

    // An older serial means that the text changed meanwhile, which happens when typing fast: it's still applied. Unless
    // it's from before being activated: it was for another field.
    if (!res.current() || !res.m_active || Int32(serial - res.m_activationDone) < 0)
        return;

    res.m_textInput->apply(edit);
}

void RInputMethod::get_input_popup_surface(wl_client */*client*/, wl_resource *resource, UInt32 id, wl_resource *surface)
{
    auto &res { Get(resource) };
    LSurface *lSurface { static_cast<Wayland::RWlSurface*>(wl_resource_get_user_data(surface))->surface() };

    if (!lSurface->imp()->canHostRole())
    {
        res.postError(ZWP_INPUT_METHOD_V2_ERROR_ROLE, "Given wl_surface has another role.");
        return;
    }

    new RInputPopupSurface(&res, lSurface, id);
}

void RInputMethod::grab_keyboard(wl_client */*client*/, wl_resource *resource, UInt32 id)
{
    new RInputMethodKeyboardGrab(&Get(resource), id);
}

void RInputMethod::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RInputMethod::done() noexcept
{
    m_doneCount++;
    zwp_input_method_v2_send_done(resource());
}

void RInputMethod::surroundingText(const LTextInput::State &state) noexcept
{
    if (!state.hasSurroundingText)
        return;

    zwp_input_method_v2_send_surrounding_text(resource(), state.surroundingText.c_str(), state.cursor, state.anchor);
    zwp_input_method_v2_send_text_change_cause(resource(), state.changedByInputMethod ? 0 : 1);
}

void RInputMethod::contentType(const LTextInput::State &state) noexcept
{
    // Newer hints are unknown to this protocol
    zwp_input_method_v2_send_content_type(resource(), state.hints.get() & 0x3ff, state.purpose);
}

void RInputMethod::activate(const LTextInput::State &state) noexcept
{
    m_active = true;
    m_pending = {};
    zwp_input_method_v2_send_activate(resource());
    surroundingText(state);
    contentType(state);
    done();
    m_activationDone = m_doneCount;
}

void RInputMethod::deactivate() noexcept
{
    if (!m_active)
        return;

    m_active = false;
    zwp_input_method_v2_send_deactivate(resource());
    done();
}

void RInputMethod::stateChanged(const LTextInput::State &state, CZBitset<LTextInput::Changes> changes) noexcept
{
    if (!m_active || !changes.has(LTextInput::SurroundingTextChanged | LTextInput::ContentTypeChanged))
        return;

    if (changes.has(LTextInput::SurroundingTextChanged))
        surroundingText(state);

    if (changes.has(LTextInput::ContentTypeChanged))
        contentType(state);

    done();
}

void RInputMethod::unavailable() noexcept
{
    zwp_input_method_v2_send_unavailable(resource());
}
