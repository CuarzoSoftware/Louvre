#pragma once

#include "SurfaceView.h"
#include <CZ/Louvre/Roles/LSurface.h>

using namespace CZ;

class Surface final : public LSurface
{
public:
    using LSurface::LSurface;

    void mappingChanged() override;
    void appMenuChanged() override;
    void damageChanged() override;

    // The nodes that show it
    SurfaceView view { *this };
};
