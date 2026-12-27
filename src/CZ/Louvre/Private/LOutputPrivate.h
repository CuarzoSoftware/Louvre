#ifndef LOUTPUTPRIVATE_H
#define LOUTPUTPRIVATE_H

#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/LMargins.h>
#include <CZ/Ream/RSurface.h>
#include <CZ/Ream/RImage.h>
#include <CZ/Core/Events/CZPresentationEvent.h>
#include <CZ/Core/CZBitset.h>
#include <CZ/Core/CZWeak.h>
#include <atomic>
#include <deque>
#include <mutex>
#include <unordered_map>
#include <future>
#include <list>
#include <mutex>
#include <queue>
#include <unordered_map>

using namespace CZ;

struct LOutput::Params
{
    std::shared_ptr<LBackendOutput> backend;
};

LPRIVATE_CLASS_NO_COPY(LOutput)

    CZWeak<LGlobal> global;

    enum StateFlags : UInt32
    {
        UsingFractionalScale                = static_cast<UInt32>(1) << 0,
        OversamplingEnabled                 = static_cast<UInt32>(1) << 1,
        PendingRepaint                      = static_cast<UInt32>(1) << 2,
        CursorPlaneEnabled                  = static_cast<UInt32>(1) << 3,
        NeedsFullRepaint                    = static_cast<UInt32>(1) << 4,
        IsBlittingFramebuffers              = static_cast<UInt32>(1) << 5,
        IsInPaintGL                         = static_cast<UInt32>(1) << 6,
    };

    LOutputPrivate(LOutput *output) noexcept : output(output) {}

    // Using bitset instead of a booleans to save some bytes
    CZBitset<StateFlags> stateFlags { OversamplingEnabled | CursorPlaneEnabled };

    // The current state of the output
    State state { Uninitialized };

    // Handle to the output (some internals require the public API)
    LOutput *output;

    // Framebuffer for fractional scaling with oversampling
    std::shared_ptr<RSurface> osSurface;
    UInt32 osAge { 0 }; // Age of osSurface for the compositor: 0 just (re)created, else 1

    // Damage of the last frames (buffer coords), to blit osSurface into backend images of any age
    std::deque<SkRegion> osDamageRing;

    // Software cursor (outputs without a cursor plane), in output-local surface coordinates
    SkIRect swCursorRect {};     // Where it's painted this frame (empty: not painted)
    SkIRect swCursorPrevRect {}; // Where it was painted the previous frame
    SkRegion swCursorDamage;     // See LOutput::softwareCursorDamage()

    // Part of the output shown magnified (compositor-global coords, empty: none), see LOutput::setZoomRect()
    SkRect zoomRect { SkRect::MakeEmpty() };

    // Accepted image capture sessions painting the cursor (the cursor plane is off while > 0)
    Int32 softwareCursorCaptures { 0 };

    // Image capture sessions of this output: damage, and frames copied with or without the cursor
    void accumulateCaptureDamage() noexcept;
    void captureFrames(bool withCursor) noexcept;

    // The wp_fractional_v1 scale set with setScale() returned with fractionalScale()
    Float32 fractionalScale { 1.f };

    // The wl_output scale used for rendering ceil(fractionalScale)
    Float32 scale { 1.f };

    // Transform set with LOutput::setTransform()
    CZTransform transform { CZTransform::Normal };

    // Rect in surface coordinates
    SkIRect rect { 0, 0, 0, 0 };

    /* Size in buffer coorinates, width and height are swapped if transform has 90° rotation.
     * It also differs from the current mode size when using a fractional scale */
    SkISize bufferSize { 0, 0 };

    // Checked witin backend...GL() methods below, trigger resizeGL() and moveGL() when != to rect
    SkIPoint lastPos { 0, 0 };
    SkISize lastSize { 0, 0 };

    // The position clients were last told, see updateGlobalsPos()
    SkIPoint sentPos { 0, 0 };

    void resizeOSSurface() noexcept;
    void damageToBufferCoords() noexcept;
    void blitFramebuffers() noexcept;
    void blitFractionalScaleFb() noexcept;

    // Software cursor
    void updateSoftwareCursor() noexcept;
    void drawSoftwareCursor() noexcept;
    bool isOversampling() const noexcept { return stateFlags.hasAll(UsingFractionalScale | OversamplingEnabled) && osSurface; }

    // An output-local surface coords region to buffer coords (transform and fractional scale)
    SkRegion localToBuffer(const SkRegion &region) const noexcept;

    // DRM Lease
    bool leasable { false };
    CZWeak<Protocols::DRMLease::RDRMLease> lease;
    std::vector<Protocols::DRMLease::RDRMLeaseConnector*> drmLeaseConnectorRes;

    // Wlr Output Management
    std::vector<Protocols::WlrOutputManagement::RWlrOutputHead*> wlrOutputHeads;

    // From the last gamma LUT set by a client
    CZWeak<Protocols::GammaControl::RZwlrGammaControlV1> wlrGammaControl;

    // Thread sync stuff
    std::promise<bool> initPromise;
    std::promise<bool> unitPromise;
    std::thread::id threadId;

    CZWeak<LSessionLockRole> sessionLockRole;
    void removeFromSessionLockPendingRepaint() noexcept;

    /* Functions called by the backend, from a render thread */

    // Notifies the successful output initialization
    void backendInitializeGL();
    void backendPaintGL();

    // Notifies that the backend changed the scale or current mode size
    void backendResizeGL() noexcept;
    void backendUninitializeGL();
    void backendPresented(const CZPresentationTime &info) noexcept;
    void backendDiscarded(UInt64 paintEventId) noexcept;

    /* Direct scanout (LOutput::scanout()) */

    // From any thread: queued, handled by handleScanoutEvents()
    void backendScanoutReleased(UInt64 id) noexcept;
    void backendScanoutFailed(UInt64 id, int error) noexcept;

    // With the compositor locked: releases the buffers no longer read, blacklists the failed ones
    void handleScanoutEvents() noexcept;

    LScanoutResult tryScanout(LSurface *surface) noexcept;

    // What Louvre checks before asking the backend (see LOutput::checkScanout())
    LScanoutResult scanoutChecks(LSurface *surface, LDMABuffer **outBuffer = nullptr, SkRect *outSrc = nullptr) noexcept;

    // A buffer presented directly, until the backend releases it (by scanout id). Under the compositor lock.
    struct ScanoutHold
    {
        std::shared_ptr<RImage> image;
        CZWeak<LDMABuffer> buffer;
    };
    std::unordered_map<UInt64, ScanoutHold> scanoutHolds;
    UInt64 scanoutSerial { 0 };

    std::mutex scanoutEventsMutex;
    std::vector<UInt64> scanoutReleasedQueue, scanoutFailedQueue;

    // dma-buf feedback suggesting buffers this output can present directly (see LSurface::setScanoutFeedbackOutput())
    std::shared_ptr<LDMAFeedback> scanoutFeedback() noexcept;
    std::shared_ptr<LDMAFeedback> cachedScanoutFeedback;
    bool scanoutFeedbackBuilt { false };

    CZWeak<LSurface> scanoutSurface; // Presented directly by the last paintGL()
    bool scannedOut { false };       // In the current paintGL()
    LScanoutResult lastScanoutResult { LScanoutResult::Unsupported };
    void updateRect();
    void updateGlobals();
    void updateGlobalsPos() noexcept; // Only the position, if it changed since the last time it was sent
    void updateHeadsMode() noexcept;  // The current mode, to wlr-output-management clients

    // Send discard events to unpresented surfaces after a paintGL event
    void handleUnpresentedSurfaces() noexcept;
    // Marked as presented in paintGL but waiting for a page flip/discard
    // Handled when the output sends an CZPresentationEvent
    std::list<CZWeak<Protocols::PresentationTime::RPresentationFeedback>> waitingPresentationFeedback;
    // Presented/discarded frames
    std::queue<CZPresentationEvent> presentationEventQueue;

    /* Frame latency instrumentation (freeze debugging).
     * Lifecycle: repaint() request -> render thread wakes (backendPaintGL entry) -> compositor
     * lock acquired -> paintGL + blits done -> presented/discarded. Each timestamp is CZTime::Us().
     * On present, the per-phase durations are logged (CZDebug always, CZWarning above threshold),
     * pinpointing whether a stall happened before waking, waiting for the main-thread lock,
     * inside paintGL, or waiting for the page flip. */
    std::atomic<UInt64> repaintRequestUs { 0 }; // First repaint() of the pending frame (0 = none)
    std::atomic<UInt64> paintSinceUs { 0 };     // backendPaintGL in progress since (0 = not painting)

    struct FrameTiming
    {
        UInt64 requestUs; // repaint() request (0 = frame triggered by the backend, not repaint())
        UInt64 wakeUs;    // backendPaintGL entry
        UInt64 lockUs;    // compositor lock acquired
        UInt64 endUs;     // paintGL + blits + flush done
    };

    std::mutex frameTimingsMutex;
    std::unordered_map<UInt64, FrameTiming> frameTimings; // Keyed by backend paintEventId
    void logFrameTiming(UInt64 paintEventId, bool discarded) noexcept;

    std::list<LExclusiveZone*> exclusiveZones;
    SkIRect availableGeometry { 0, 0, 0, 0 };
    LMargins exclusiveEdges;
    void updateExclusiveZones() noexcept;
    void updateLayerSurfacesMapping() noexcept;
};

#endif // LOUTPUTPRIVATE_H
