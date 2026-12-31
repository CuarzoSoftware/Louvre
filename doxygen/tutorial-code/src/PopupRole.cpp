#include "PopupRole.h"
#include <CZ/Louvre/Cursor/LCursor.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/Seat/LOutput.h>

void PopupRole::configureRequest()
{
    LOutput *output { cursor()->output() };

    if (!output)
        return LPopupRole::configureRequest();

    // Its first image will have the scale of this screen
    surface()->sendOutputEnterEvent(output);

    // Inside the screen, and not over the panels
    setBounds(output->availableGeometry().makeOffset(output->pos()));
    configureRect(calculateUnconstrainedRect());
}
