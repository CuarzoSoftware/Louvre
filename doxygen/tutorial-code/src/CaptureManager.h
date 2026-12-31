#pragma once

#include <CZ/Louvre/Manager/LImageCaptureManager.h>

using namespace CZ;

class CaptureManager final : public LImageCaptureManager
{
public:
    using LImageCaptureManager::LImageCaptureManager;

    // An app wants to capture a screen or a window
    void sessionRequest(LImageCaptureSession *session) override;

    // It doesn't want to anymore
    void sessionDestroyed(LImageCaptureSession *session) override;
};
