#include "CaptureManager.h"
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Manager/LImageCaptureSession.h>
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/Roles/LSurface.h>

// The dock shows a small picture of each minimized window
static bool IsDock(LClient *client)
{
    for (LSurface *surface : compositor()->surfaces())
        if (surface->client() == client && surface->layerRole() && surface->layerRole()->scope() == "cz-shelf-dock")
            return true;

    return false;
}

void CaptureManager::sessionRequest(LImageCaptureSession *session)
{
    if (session->toplevel() && IsDock(session->client()))
        session->accept();
    else
        // The app waits until it's accepted or stopped. The next frame shows the dialog
        compositor()->repaintAllOutputs();
}

void CaptureManager::sessionDestroyed(LImageCaptureSession *)
{
    compositor()->repaintAllOutputs();
}
