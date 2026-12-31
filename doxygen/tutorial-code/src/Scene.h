#pragma once

#include "CaptureDialog.h"
#include <CZ/AK/AKApp.h>
#include <CZ/AK/AKScene.h>
#include <CZ/AK/Nodes/AKContainer.h>
#include <vector>

using namespace CZ;

class Scene
{
public:
    Scene();

    // Updates the nodes with the state of the surfaces
    void sync();

    // Replaces the children of a node, unless they're already those
    static void SetChildren(AKNode &node, const std::vector<AKNode*> &children);

    std::shared_ptr<AKApp> app { AKApp::GetOrMake() };
    std::shared_ptr<AKScene> scene { AKScene::Make() };
    AKContainer root;

    // From the bottom to the top
    AKContainer desktop { YGFlexDirectionColumn, false, &root };
    AKContainer animations { YGFlexDirectionColumn, false, &root };
    AKContainer dragIcon { YGFlexDirectionColumn, false, &root };
    AKContainer lockScreen { YGFlexDirectionColumn, false, &root };
    CaptureDialog captureDialog { &root };
};
