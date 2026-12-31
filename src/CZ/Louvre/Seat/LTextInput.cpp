#include <CZ/Louvre/Protocols/InputMethod/RInputMethodKeyboardGrab.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputPopupSurface.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethod.h>
#include <CZ/Louvre/Protocols/TextInput/RTextInput.h>
#include <CZ/Louvre/Private/LKeyboardPrivate.h>
#include <CZ/Louvre/Manager/LSessionLockManager.h>
#include <CZ/Louvre/Roles/LInputPopupRole.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LTextInput.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>
#include <algorithm>
#include <cassert>

using namespace CZ;
using namespace CZ::Protocols::TextInput;
using namespace CZ::Protocols::InputMethod;

LTextInput::LTextInput(const void *params) noexcept : LFactoryObject(FactoryObjectType)
{
    assert(params != nullptr && "Invalid parameter passed to LTextInput constructor.");
    LTextInput **ptr { (LTextInput**) params };
    assert(*ptr == nullptr && *ptr == seat()->textInput() && "Only a single LTextInput instance can exist.");
    *ptr = this;
}

LTextInput::~LTextInput() noexcept
{
    notifyDestruction();
}

LSurface *LTextInput::surface() const noexcept
{
    return m_active ? m_focus.get() : nullptr;
}

const LTextInput::State &LTextInput::state() const noexcept
{
    static const State none {};
    return m_active && m_current ? m_current->state() : none;
}

SkIRect LTextInput::cursorRect() const noexcept
{
    const LSurface *surface { this->surface() };

    if (!surface)
        return SkIRect::MakeEmpty();

    const SkIPoint pos { surface->rolePos() };

    if (state().hasCursorRect)
        return state().cursorRect.makeOffset(pos.x(), pos.y());

    return SkIRect::MakeXYWH(pos.x(), pos.y() + surface->size().height(), 0, 0);
}

bool LTextInput::apply(const Edit &edit) noexcept
{
    if (!m_active || !m_current)
        return false;

    m_preedit = edit.preedit;
    m_current->apply(edit);
    return true;
}

LClient *LTextInput::inputMethod() const noexcept
{
    return m_method ? m_method->client() : nullptr;
}

RInputMethodKeyboardGrab *LTextInput::inputMethodGrab() const noexcept
{
    return m_method ? m_method->grab() : nullptr;
}

RInputMethodKeyboardGrab *LTextInput::grab() const noexcept
{
    return m_active && m_method && m_method->active() ? m_method->grab() : nullptr;
}

bool LTextInput::keyboardGrabbed() const noexcept
{
    return grab() != nullptr;
}

std::vector<LClient*> LTextInput::inputMethods() const noexcept
{
    std::vector<LClient*> list;

    for (const RInputMethod *method : m_methods)
        list.emplace_back(method->client());

    return list;
}

bool LTextInput::setInputMethod(LClient *client) noexcept
{
    // The default one: the last one that doesn't wait
    for (auto it { m_methods.rbegin() }; it != m_methods.rend(); it++)
        if (client ? (*it)->client() == client : std::find(m_waiting.begin(), m_waiting.end(), *it) == m_waiting.end())
        {
            useMethod(*it);
            return true;
        }

    if (!client)
        useMethod(nullptr);

    return !client;
}

void LTextInput::dismissInputMethod() noexcept
{
    if (!m_method)
        return;

    RInputMethod *method { m_method };
    removeMethod(method);
    method->unavailable();
}

bool LTextInput::addMethod(RInputMethod *method) noexcept
{
    const InputMethodUse use { inputMethodRequest(method->client()) };

    if (use == Reject)
        return false;

    const bool usesWaiting { m_method && std::find(m_waiting.begin(), m_waiting.end(), m_method.get()) != m_waiting.end() };
    m_methods.emplace_back(method);

    if (use == Wait)
        m_waiting.emplace_back(method);
    else if (!usesWaiting) // Otherwise once that one is done
        useMethod(method);

    return true;
}

void LTextInput::removeMethod(RInputMethod *method) noexcept
{
    if (std::erase(m_methods, method) == 0)
        return;

    std::erase(m_waiting, method);

    if (m_method == method)
        setInputMethod(nullptr);
}

void LTextInput::useMethod(RInputMethod *method) noexcept
{
    if (m_method == method)
        return;

    RInputMethod *prev { m_method };

    // The next one doesn't know about it
    if (!m_preedit.empty())
    {
        Edit edit;
        edit.commit = m_preedit;
        apply(edit);
    }

    m_method.reset(method);

    if (prev)
    {
        prev->deactivate();

        for (RInputPopupSurface *popup : prev->popups())
            popup->role()->update();
    }

    if (seat()->keyboard())
        seat()->keyboard()->imp()->inputMethodChanged();

    if (m_method && m_active)
        m_method->activate(state());

    updatePopups();
}

std::vector<LInputPopupRole*> LTextInput::popups() const noexcept
{
    std::vector<LInputPopupRole*> list;

    if (m_method)
        for (RInputPopupSurface *popup : m_method->popups())
            list.emplace_back(popup->role());

    return list;
}

void LTextInput::syncFocus() noexcept
{
    const bool locked { sessionLockManager() && sessionLockManager()->state() != LSessionLockManager::Unlocked };
    LSurface *surface { locked || !seat()->keyboard() ? nullptr : seat()->keyboard()->focus() };

    if (m_focus == surface)
        return;

    CZWeak<LSurface> prev { m_focus };
    m_focus.reset();

    if (prev)
        for (RTextInput *res : m_resources)
            if (res->client() == prev->client())
                res->leave(prev);

    setCurrent(nullptr, false);

    // It may have changed in activeChanged()
    if (m_focus || !surface || seat()->keyboard()->focus() != surface)
        return;

    m_focus.reset(surface);

    for (RTextInput *res : m_resources)
        if (res->client() == surface->client())
            res->enter(*surface);
}

void LTextInput::focusDestroyed() noexcept
{
    m_focus.reset();

    for (RTextInput *res : m_resources)
        res->leave(nullptr);

    setCurrent(nullptr, false);
}

void LTextInput::surfaceCommitted(LSurface &surface) noexcept
{
    if (m_current && m_focus == &surface)
        m_current->surfaceCommitted();
}

void LTextInput::setCurrent(RTextInput *res, bool reset) noexcept
{
    const bool prevActive { m_active };
    m_current.reset(res);
    m_active = res != nullptr;

    if (reset || !m_active)
        m_preedit.clear();

    if (m_method)
    {
        if (!m_active)
            m_method->deactivate();
        else if (reset || !prevActive)
            m_method->activate(res->state());
    }

    // The keys are for the focus again
    if (prevActive && !m_active && inputMethodGrab() && seat()->keyboard())
        seat()->keyboard()->imp()->syncModifiers();

    updatePopups();

    if (prevActive != m_active)
        activeChanged();
    else if (m_active)
        stateChanged(SurroundingTextChanged | ContentTypeChanged | CursorRectChanged | ActionsChanged);
}

void LTextInput::currentChanged(CZBitset<Changes> changes) noexcept
{
    if (changes.get() == 0)
        return;

    if (m_method)
        m_method->stateChanged(state(), changes);

    if (changes.has(CursorRectChanged))
        updatePopups();

    stateChanged(changes);
}

void LTextInput::updatePopups() noexcept
{
    for (LInputPopupRole *popup : popups())
        popup->update();
}
