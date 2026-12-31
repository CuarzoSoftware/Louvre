#pragma once

#include <CZ/AK/Effects/AKBackgroundBlurEffect.h>
#include <CZ/Louvre/Roles/LBackgroundBlur.h>

using namespace CZ;

// The blur behind a surface, or behind a part of it
class BackgroundBlur final : public LBackgroundBlur
{
public:
    using LBackgroundBlur::LBackgroundBlur;

    void configureRequest() override;
    void propsChanged(CZBitset<PropChanges> changes, const Props &prevProps) override;

private:
    void updateMaterial();

    AKBackgroundBlurEffect m_effect;
};
