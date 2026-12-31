#include <CZ/Louvre/Roles/LInputPopupRole.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LTextInput.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/LCompositor.h>
#include <algorithm>

using namespace CZ;

//! [rolePos]
SkIPoint LInputPopupRole::rolePos() const
{
    const SkIRect cursor { seat()->textInput()->cursorRect() };
    const SkIRect area { bounds() };

    // Only the part that takes input counts: it may have margins for its shadow
    const SkRegion &input { surface()->inputRegion() };
    const SkIRect geometry { input.isEmpty() ? SkIRect::MakeSize(surface()->size()) : input.getBounds() };
    const SkISize size { geometry.size() };
    SkIPoint pos { cursor.left(), cursor.bottom() };

    if (area.isEmpty())
        return pos - geometry.topLeft();

    // Above the text if there's no room below it
    if (pos.y() + size.height() > area.bottom() && cursor.top() - size.height() >= area.top())
        pos.fY = cursor.top() - size.height();

    pos.fX = std::max(std::min(pos.x(), area.right() - size.width()), area.left());
    pos.fY = std::max(std::min(pos.y(), area.bottom() - size.height()), area.top());
    return pos - geometry.topLeft();
}
//! [rolePos]

//! [bounds]
SkIRect LInputPopupRole::bounds() const
{
    const SkIRect cursor { seat()->textInput()->cursorRect() };

    for (LOutput *output : compositor()->outputs())
        if (output->rect().contains(cursor.left(), (cursor.top() + cursor.bottom()) / 2))
            return output->rect();

    // The cursor is out of the screens: the one with most of the window
    if (LSurface *surface { seat()->textInput()->surface() })
        if (LOutput *output { compositor()->mostIntersectedOutput(SkIRect::MakePtSize(surface->rolePos(), surface->size())) })
            return output->rect();

    return SkIRect::MakeEmpty();
}
//! [bounds]
