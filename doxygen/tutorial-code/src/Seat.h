#pragma once

#include <CZ/Louvre/Seat/LSeat.h>

using namespace CZ;

class Seat final : public LSeat
{
public:
    using LSeat::LSeat;

    // The surface that gets the input at the given point
    LSurface *surfaceAt(SkIPoint point) const noexcept override;

    void inputDevicePlugged(std::shared_ptr<CZInputDevice> device) override;
    void outputUnplugged(LOutput *output) override;
    void activeToplevelChanged(LToplevelRole *prev) noexcept override;
};
