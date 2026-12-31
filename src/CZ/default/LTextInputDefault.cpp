#include <CZ/Louvre/Seat/LTextInput.h>

using namespace CZ;

//! [activeChanged]
void LTextInput::activeChanged()
{
    /* No default implementation. */
}
//! [activeChanged]

//! [stateChanged]
void LTextInput::stateChanged(CZBitset<Changes> changes)
{
    CZ_UNUSED(changes)
}
//! [stateChanged]

//! [inputMethodRequest]
LTextInput::InputMethodUse LTextInput::inputMethodRequest(LClient *client)
{
    // Any client can be it by default (unsafe), see LCompositor::globalsFilter()
    CZ_UNUSED(client)
    return inputMethods().empty() ? Use : Reject;
}
//! [inputMethodRequest]

//! [inputPanelRequest]
void LTextInput::inputPanelRequest(bool show)
{
    CZ_UNUSED(show)
}
//! [inputPanelRequest]
