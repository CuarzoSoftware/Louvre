#pragma once

#include "Decoration.h"
#include "ToplevelRole.h"
#include <CZ/Core/CZWeak.h>
#include <CZ/Louvre/Seat/LPointer.h>

using namespace CZ;

class Pointer final : public LPointer
{
public:
    using LPointer::LPointer;

    void pointerMoveEvent(const CZPointerMoveEvent &event) override;
    void pointerButtonEvent(const CZPointerButtonEvent &event) override;

private:
    bool grabWindow(const CZPointerButtonEvent &event);

    // Window being moved or resized, and the button that does it
    CZWeak<ToplevelRole> m_window;

    // Title bars under the pointer, and with a button pressed
    CZWeak<Decoration> m_hovered, m_pressed;
    UInt32 m_button { 0 };
};
