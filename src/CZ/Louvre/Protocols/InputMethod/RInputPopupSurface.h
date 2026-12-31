#ifndef RINPUTPOPUPSURFACE_H
#define RINPUTPOPUPSURFACE_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/skia/core/SkRect.h>
#include <memory>

class CZ::Protocols::InputMethod::RInputPopupSurface final : public LResource
{
public:

    RInputMethod *inputMethodRes() const noexcept { return m_inputMethodRes; }
    LInputPopupRole *role() const noexcept { return m_role.get(); }

    /******************** REQUESTS ********************/

    static void destroy(wl_client *client, wl_resource *resource);
    using LResource::destroy;

    /******************** EVENTS ********************/

    void textInputRectangle(const SkIRect &rect) noexcept; // Only if it changed

private:
    friend class RInputMethod;
    RInputPopupSurface(RInputMethod *inputMethod, LSurface *surface, UInt32 id) noexcept;
    ~RInputPopupSurface() noexcept;
    CZWeak<RInputMethod> m_inputMethodRes;
    std::unique_ptr<LInputPopupRole> m_role;
    SkIRect m_rect { 0, 0, 0, 0 };
};

#endif // RINPUTPOPUPSURFACE_H
