#pragma once

#include <CZ/AK/AKTarget.h>
#include <CZ/Louvre/Seat/LOutput.h>

using namespace CZ;

class Output final : public LOutput
{
public:
    using LOutput::LOutput;

    void initializeGL() override;
    void paintGL() override;
    void uninitializeGL() override;
    void availableGeometryChanged() override;

private:
    void updateSurfaces();

    // The part of the scene shown by this screen
    std::shared_ptr<AKTarget> m_target;
    bool m_syncing { false };
};
