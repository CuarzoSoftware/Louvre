#pragma once

#include <CZ/Louvre/Roles/LPopupRole.h>

using namespace CZ;

class PopupRole final : public LPopupRole
{
public:
    using LPopupRole::LPopupRole;

    void configureRequest() override;
};
