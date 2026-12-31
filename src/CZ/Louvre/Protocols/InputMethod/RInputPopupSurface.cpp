#include <CZ/Louvre/Protocols/InputMethod/input-method-unstable-v2.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputPopupSurface.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethod.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>
#include <CZ/Louvre/Private/LFactory.h>
#include <CZ/Louvre/Roles/LInputPopupRole.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Core/Utils/CZVectorUtils.h>

using namespace CZ;
using namespace CZ::Protocols::InputMethod;

static const struct zwp_input_popup_surface_v2_interface imp
{
    .destroy = &RInputPopupSurface::destroy
};

RInputPopupSurface::RInputPopupSurface(RInputMethod *inputMethod, LSurface *surface, UInt32 id) noexcept :
    LResource(
        inputMethod->client(),
        &zwp_input_popup_surface_v2_interface,
        inputMethod->version(),
        id,
        &imp),
    m_inputMethodRes(inputMethod)
{
    LInputPopupRole::Params params { this, surface };
    m_role.reset(LFactory::createObject<LInputPopupRole>(&params));
    inputMethod->m_popups.emplace_back(this);
    surface->imp()->notifyRoleChange();
    surface->imp()->setLayer(LLayerOverlay);
    role()->update();
}

RInputPopupSurface::~RInputPopupSurface() noexcept
{
    if (inputMethodRes())
        CZVectorUtils::RemoveOne(inputMethodRes()->m_popups, this);

    compositor()->onAnticipatedObjectDestruction(role());
    role()->surface()->imp()->setMapped(false);
    role()->surface()->imp()->setRole(nullptr, true);
}

/******************** REQUESTS ********************/

void RInputPopupSurface::destroy(wl_client */*client*/, wl_resource *resource)
{
    wl_resource_destroy(resource);
}

/******************** EVENTS ********************/

void RInputPopupSurface::textInputRectangle(const SkIRect &rect) noexcept
{
    if (m_rect == rect)
        return;

    m_rect = rect;
    zwp_input_popup_surface_v2_send_text_input_rectangle(resource(), rect.x(), rect.y(), rect.width(), rect.height());
}
