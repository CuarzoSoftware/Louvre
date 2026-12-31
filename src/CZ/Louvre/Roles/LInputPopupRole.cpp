#include <CZ/Louvre/Protocols/InputMethod/RInputPopupSurface.h>
#include <CZ/Louvre/Protocols/InputMethod/RInputMethod.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>
#include <CZ/Louvre/Roles/LInputPopupRole.h>
#include <CZ/Louvre/Seat/LTextInput.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>

using namespace CZ;
using namespace CZ::Protocols::InputMethod;

LInputPopupRole::LInputPopupRole(const void *params) noexcept :
    LBaseSurfaceRole(FactoryObjectType,
        static_cast<const Params*>(params)->resource,
        static_cast<const Params*>(params)->surface,
        LSurface::Role::InputPopup)
{}

LInputPopupRole::~LInputPopupRole() noexcept
{
    validateDestructor();
    notifyDestruction();
}

void LInputPopupRole::update() noexcept
{
    auto *res { static_cast<RInputPopupSurface*>(resource()) };
    const LTextInput *textInput { seat()->textInput() };

    if (!res || !surface() || !textInput)
        return;

    const bool visible { surface()->hasBuffer() && res->inputMethodRes() && res->inputMethodRes()->active() && textInput->active() };

    if (visible)
    {
        const SkIPoint pos { rolePos() };
        const SkIRect rect { SkIRect::MakePtSize(pos, surface()->size()) };

        for (LOutput *output : compositor()->outputs())
        {
            if (SkIRect::Intersects(output->rect(), rect))
                surface()->sendOutputEnterEvent(output);
            else
            {
                if (surface()->mapped())
                    output->repaint(); // It may have been there
                surface()->sendOutputLeaveEvent(output);
            }
        }

        res->textInputRectangle(textInput->cursorRect().makeOffset(-pos.x(), -pos.y()));

        if (m_lastPos != pos)
        {
            m_lastPos = pos;
            surface()->repaintOutputs();
        }

        if (!surface()->mapped())
        {
            surface()->raise(); // Above the rest of the layer
            surface()->imp()->setMapped(true);
        }
    }
    else
        surface()->imp()->setMapped(false);
}

void LInputPopupRole::applyCommit() noexcept
{
    update();
}
