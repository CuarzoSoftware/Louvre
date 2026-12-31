#pragma once

#include <CZ/Louvre/Roles/LLayerRole.h>

using namespace CZ;

class LayerRole final : public LLayerRole
{
public:
    using LLayerRole::LLayerRole;

    SkIPoint rolePos() const override;
};
