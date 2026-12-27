#include <CZ/Louvre/Protocols/Tablet/RTablet.h>
#include <CZ/Louvre/Protocols/Tablet/RTabletPad.h>
#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LTabletPad.h>
#include <CZ/Core/CZInputDevice.h>
#include <CZ/Core/CZTime.h>
#include <CZ/Core/Events/CZTabletPadButtonEvent.h>
#include <CZ/Core/Events/CZTabletPadDialEvent.h>
#include <CZ/Core/Events/CZTabletPadModeEvent.h>
#include <CZ/Core/Events/CZTabletPadRingEvent.h>
#include <CZ/Core/Events/CZTabletPadStripEvent.h>
#include <algorithm>

using namespace CZ;

LTabletPad::LTabletPad(std::shared_ptr<CZInputDevice> device) noexcept : m_device(std::move(device))
{
    m_modes.resize(info().groups.size(), 0);
    m_focus.setOnDestroyCallback([this](LSurface*) { leaveFocus(); });
}

LTabletPad::~LTabletPad() noexcept
{
    // They still need it to release what's pressed
    for (auto *res : m_resources)
        res->removed();

    m_resources.clear();
    notifyDestruction();
}

const CZTabletPadInfo &LTabletPad::info() const noexcept
{
    // Never nullptr, see LTablet::devicePlugged()
    return *m_device->padInfo;
}

bool LTabletPad::isSupportedBy(const LClient *client) const noexcept
{
    return std::any_of(m_resources.begin(), m_resources.end(), [client](const auto *res) {
        return res->client() == client && res->findTablet();
    });
}

void LTabletPad::setTablet(const std::shared_ptr<CZInputDevice> &tablet) noexcept
{
    if (m_tablet == tablet)
        return;

    // Clients are told about it when it enters their surfaces
    leaveFocus();
    m_tablet = tablet;
    enterFocus();
}

void LTabletPad::enterFocus(Protocols::Tablet::RTabletPad *res) noexcept
{
    if (!m_focus || !m_focus->surfaceResource())
        return;

    const UInt32 ms { CZTime::Ms() };
    const UInt32 serial { CZTime::NextSerial() };

    for (auto *r : m_resources)
        if (r->client() == m_focus->client() && !r->entered() && (!res || r == res))
            r->enter(ms, serial, m_focus->surfaceResource());
}

void LTabletPad::leaveFocus() noexcept
{
    const UInt32 ms { CZTime::Ms() };
    const UInt32 serial { CZTime::NextSerial() };

    for (auto *res : m_resources)
        res->leave(ms, serial);
}

void LTabletPad::setFocus(LSurface *surface) noexcept
{
    if (m_focus == surface)
        return;

    leaveFocus();
    m_focus.reset(surface);
    enterFocus();
}

void LTabletPad::sendButtonEvent(const CZTabletPadButtonEvent &event) noexcept
{
    for (auto *res : m_resources)
        if (res->entered())
            res->button(event);
}

void LTabletPad::sendRingEvent(const CZTabletPadRingEvent &event) noexcept
{
    for (auto *res : m_resources)
        if (res->entered())
            res->ring(event);
}

void LTabletPad::sendStripEvent(const CZTabletPadStripEvent &event) noexcept
{
    for (auto *res : m_resources)
        if (res->entered())
            res->strip(event);
}

void LTabletPad::sendDialEvent(const CZTabletPadDialEvent &event) noexcept
{
    for (auto *res : m_resources)
        if (res->entered())
            res->dial(event);
}

void LTabletPad::sendModeEvent(const CZTabletPadModeEvent &event) noexcept
{
    for (auto *res : m_resources)
        if (res->entered())
            res->mode(event);
}
