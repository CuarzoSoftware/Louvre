#pragma once

#include "Decoration.h"
#include <CZ/AK/Nodes/AKContainer.h>
#include <CZ/AK/Nodes/AKImage.h>
#include <CZ/Core/CZLinearAnimation.h>
#include <memory>

using namespace CZ;

class Surface;

// The nodes of a surface, and of everything that belongs to it
class SurfaceView final : public AKContainer
{
public:
    SurfaceView(Surface &surface);

    // Copies the state of the surface
    void sync();

    // Makes it appear little by little
    void fadeIn();

    Surface &surface;

    // From the bottom to the top
    AKContainer frame { YGFlexDirectionColumn, false, this };    // Title bar and shadow
    AKContainer below { YGFlexDirectionColumn, false, this };    // Subsurfaces
    AKImage image { this };
    AKContainer above { YGFlexDirectionColumn, false, this };    // Subsurfaces
    AKContainer children { YGFlexDirectionColumn, false, this }; // Menus and dialogs

private:
    std::unique_ptr<Decoration> m_decoration;
    CZLinearAnimation m_fade;
};
