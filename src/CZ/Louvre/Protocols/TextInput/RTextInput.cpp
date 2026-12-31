#include <CZ/Louvre/Protocols/TextInput/text-input-unstable-v3.h>
#include <CZ/Louvre/Protocols/TextInput/GTextInputManager.h>
#include <CZ/Louvre/Protocols/TextInput/RTextInput.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Core/Utils/CZVectorUtils.h>
#include <CZ/Core/CZTime.h>

using namespace CZ;
using namespace CZ::Protocols::TextInput;

static const struct zwp_text_input_v3_interface imp
{
    .destroy = &RTextInput::destroy,
    .enable = &RTextInput::enable,
    .disable = &RTextInput::disable,
    .set_surrounding_text = &RTextInput::set_surrounding_text,
    .set_text_change_cause = &RTextInput::set_text_change_cause,
    .set_content_type = &RTextInput::set_content_type,
    .set_cursor_rectangle = &RTextInput::set_cursor_rectangle,
    .commit = &RTextInput::commit,
#if LOUVRE_TEXT_INPUT_MANAGER_VERSION >= 2
    .set_available_actions = &RTextInput::set_available_actions,
    .show_input_panel = &RTextInput::show_input_panel,
    .hide_input_panel = &RTextInput::hide_input_panel
#endif
};

static RTextInput &Get(wl_resource *resource) noexcept
{
    return *static_cast<RTextInput*>(wl_resource_get_user_data(resource));
}

RTextInput::RTextInput(GTextInputManager *manager, UInt32 id) noexcept :
    LResource(
        manager->client(),
        &zwp_text_input_v3_interface,
        manager->version(),
        id,
        &imp),
    m_textInput(seat()->textInput())
{
    if (!m_textInput)
        return;

    m_textInput->m_resources.emplace_back(this);

    if (m_textInput->m_focus && m_textInput->m_focus->client() == client())
        enter(*m_textInput->m_focus);
}

RTextInput::~RTextInput() noexcept
{
    if (!m_textInput)
        return;

    CZVectorUtils::RemoveOneUnordered(m_textInput->m_resources, this);

    if (m_textInput->m_current == this)
        m_textInput->setCurrent(nullptr, false);
}

/******************** REQUESTS ********************/

void RTextInput::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

void RTextInput::enable(wl_client */*client*/, wl_resource *resource)
{
    // What was set before it is reset
    Get(resource).m_pending = {};
    Get(resource).m_pending.enabled = true;
}

void RTextInput::disable(wl_client */*client*/, wl_resource *resource)
{
    Get(resource).m_pending = {};
    Get(resource).m_pending.enabled = false;
}

void RTextInput::set_surrounding_text(wl_client */*client*/, wl_resource *resource, const char *text, Int32 cursor, Int32 anchor)
{
    std::string str { text };
    const auto clamp = [&](Int32 pos){ return UInt32(std::clamp<Int64>(pos, 0, Int64(str.size()))); };
    const UInt32 c { clamp(cursor) }, a { clamp(anchor) };
    Get(resource).m_pending.surrounding = Pending::Surrounding { std::move(str), c, a };
}

void RTextInput::set_text_change_cause(wl_client */*client*/, wl_resource *resource, UInt32 cause)
{
    Get(resource).m_pending.inputMethodCause = cause == ZWP_TEXT_INPUT_V3_CHANGE_CAUSE_INPUT_METHOD;
}

void RTextInput::set_content_type(wl_client */*client*/, wl_resource *resource, UInt32 hint, UInt32 purpose)
{
    if (purpose > ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_TERMINAL)
        purpose = ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_NORMAL;

    Get(resource).m_pending.contentType = { hint, purpose };
}

void RTextInput::set_cursor_rectangle(wl_client */*client*/, wl_resource *resource, Int32 x, Int32 y, Int32 width, Int32 height)
{
    constexpr Int32 Max { LOUVRE_MAX_SURFACE_SIZE };
    Get(resource).m_pending.cursorRect = SkIRect::MakeXYWH(
        std::clamp(x, -Max, Max), std::clamp(y, -Max, Max), std::clamp(width, 0, Max), std::clamp(height, 0, Max));
}

void RTextInput::commit(wl_client */*client*/, wl_resource *resource)
{
    Get(resource).applyCommit();
}

#if LOUVRE_TEXT_INPUT_MANAGER_VERSION >= 2
void RTextInput::set_available_actions(wl_client */*client*/, wl_resource *resource, wl_array *actions)
{
    auto &res { Get(resource) };
    const UInt32 *action { static_cast<const UInt32*>(actions->data) };
    bool submit { false };

    for (size_t i = 0; i < actions->size / sizeof(UInt32); i++)
    {
        if (action[i] == ZWP_TEXT_INPUT_V3_ACTION_SUBMIT && !submit)
            submit = true;
        else if (action[i] == ZWP_TEXT_INPUT_V3_ACTION_NONE || action[i] == ZWP_TEXT_INPUT_V3_ACTION_SUBMIT)
        {
            res.postError(ZWP_TEXT_INPUT_V3_ERROR_INVALID_ACTION, "Invalid or duplicate action.");
            return;
        }
    }

    res.m_pending.canSubmit = submit;
}

void RTextInput::show_input_panel(wl_client */*client*/, wl_resource *resource)
{
    if (auto &res { Get(resource) }; res.m_textInput && res.m_textInput->m_current == &res)
        res.m_textInput->inputPanelRequest(true);
}

void RTextInput::hide_input_panel(wl_client */*client*/, wl_resource *resource)
{
    if (auto &res { Get(resource) }; res.m_textInput && res.m_textInput->m_current == &res)
        res.m_textInput->inputPanelRequest(false);
}
#endif

void RTextInput::applyCommit() noexcept
{
    m_commits++;
    const Pending pending { std::move(m_pending) };
    m_pending = {};

    // Not in one of its surfaces: it's told again to be enabled once it enters another
    if (!m_textInput || !m_entered)
        return;

    if (pending.enabled.has_value())
    {
        // Another one of this client is enabled already
        if (*pending.enabled && m_textInput->m_current && m_textInput->m_current != this)
            return;

        m_enabled = *pending.enabled;
        m_state = {};
        m_committedRect.reset();
    }

    if (!m_enabled)
    {
        if (m_textInput->m_current == this)
            m_textInput->setCurrent(nullptr, false);
        return;
    }

    CZBitset<LTextInput::Changes> changes;

    if (pending.surrounding)
    {
        const auto &s { *pending.surrounding };

        if (!m_state.hasSurroundingText || s.cursor != m_state.cursor || s.anchor != m_state.anchor || s.text != m_state.surroundingText)
            changes.add(LTextInput::SurroundingTextChanged);

        m_state.hasSurroundingText = true;
        m_state.surroundingText = s.text;
        m_state.cursor = s.cursor;
        m_state.anchor = s.anchor;
    }

    m_state.changedByInputMethod = pending.inputMethodCause;

    if (pending.contentType)
    {
        const CZBitset<LTextInput::Hint> hints { pending.contentType->first };
        const auto purpose { static_cast<LTextInput::Purpose>(pending.contentType->second) };

        if (hints.get() != m_state.hints.get() || purpose != m_state.purpose)
            changes.add(LTextInput::ContentTypeChanged);

        m_state.hints = hints;
        m_state.purpose = purpose;
    }

    if (pending.canSubmit && *pending.canSubmit != m_state.canSubmit)
    {
        m_state.canSubmit = *pending.canSubmit;
        changes.add(LTextInput::ActionsChanged);
    }

    if (pending.cursorRect)
    {
        // Since 2 it changes along with the content of the surface
        if (version() >= 2)
            m_committedRect = pending.cursorRect;
        else if (!m_state.hasCursorRect || m_state.cursorRect != *pending.cursorRect)
        {
            m_state.hasCursorRect = true;
            m_state.cursorRect = *pending.cursorRect;
            changes.add(LTextInput::CursorRectChanged);
        }
    }

    if (m_textInput->m_current != this || pending.enabled.has_value())
        m_textInput->setCurrent(this, true);
    else
        m_textInput->currentChanged(changes);
}

void RTextInput::surfaceCommitted() noexcept
{
    if (!m_committedRect)
        return;

    const SkIRect rect { *m_committedRect };
    m_committedRect.reset();

    if (m_state.hasCursorRect && m_state.cursorRect == rect)
        return;

    m_state.hasCursorRect = true;
    m_state.cursorRect = rect;
    m_textInput->currentChanged(LTextInput::CursorRectChanged);
}

/******************** EVENTS ********************/

void RTextInput::enter(LSurface &surface) noexcept
{
    m_entered = true;
    m_enabled = false;
    m_state = {};
    m_committedRect.reset();
    zwp_text_input_v3_send_enter(resource(), surface.surfaceResource()->resource());
}

void RTextInput::leave(LSurface *surface) noexcept
{
    if (!m_entered)
        return;

    m_entered = false;
    m_enabled = false;
    m_state = {};
    m_committedRect.reset();

    if (surface)
        zwp_text_input_v3_send_leave(resource(), surface->surfaceResource()->resource());
}

void RTextInput::apply(const LTextInput::Edit &edit) noexcept
{
    if (!edit.preedit.empty())
        zwp_text_input_v3_send_preedit_string(resource(), edit.preedit.c_str(), edit.preeditBegin, edit.preeditEnd);

    if (edit.deleteBefore || edit.deleteAfter)
        zwp_text_input_v3_send_delete_surrounding_text(resource(), edit.deleteBefore, edit.deleteAfter);

    if (!edit.commit.empty())
        zwp_text_input_v3_send_commit_string(resource(), edit.commit.c_str());

#if LOUVRE_TEXT_INPUT_MANAGER_VERSION >= 2
    if (edit.submit && m_state.canSubmit && version() >= 2)
        zwp_text_input_v3_send_action(resource(), ZWP_TEXT_INPUT_V3_ACTION_SUBMIT, CZTime::NextSerial());
#endif

    zwp_text_input_v3_send_done(resource(), m_commits);
}
