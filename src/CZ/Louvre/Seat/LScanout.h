#ifndef LSCANOUT_H
#define LSCANOUT_H

#include <CZ/Louvre/Louvre.h>
#include <CZ/Ream/Ream.h>
#include <CZ/skia/core/SkRect.h>
#include <memory>
#include <string_view>

namespace CZ
{
    /**
     * @brief Result of presenting a surface directly on an output (direct scanout).
     *
     * See LOutput::scanout().
     */
    enum class LScanoutResult
    {
        Ok,                 ///< The surface's buffer is presented directly this frame
        Unsupported,        ///< The backend can't present buffers directly (e.g. a nested Wayland session, legacy DRM)
        Disabled,           ///< Disabled (e.g. CZ_SRM_DISABLE_DIRECT_SCANOUT=1)
        NotInPaint,         ///< LOutput::scanout() was called outside LOutput::paintGL()
        NoBuffer,           ///< The surface has no dma-buf buffer (shm and single-pixel buffers can't be)
        Blacklisted,        ///< The buffer failed before (see LOutput::scanout()), it's never retried
        SizeMismatch,       ///< The surface doesn't cover the output exactly, or its buffer doesn't match the mode
        Transformed,        ///< The buffer's transform differs from the output's
        Oversampling,       ///< The output is oversampling (fractional scale)
        SoftwareCursor,     ///< The cursor is painted on this output (no cursor plane)
        ScreenCapture,      ///< The output is being captured
        NoFramebuffer,      ///< The buffer can't be imported by the output's device
        FormatUnsupported,  ///< The primary plane doesn't support the buffer's format/modifier
        NoExplicitSync,     ///< The driver needs an acquire fence (e.g. NVIDIA) and the client doesn't provide one
        FenceNotSignaled,   ///< The client's acquire fence isn't signaled and the plane can't wait for it
        TestFailed          ///< The kernel rejected the configuration
    };

    /// @brief Name of an LScanoutResult, for logs.
    inline std::string_view LScanoutResultString(LScanoutResult result) noexcept
    {
        switch (result)
        {
        case LScanoutResult::Ok:                return "Ok";
        case LScanoutResult::Unsupported:       return "Unsupported";
        case LScanoutResult::Disabled:          return "Disabled";
        case LScanoutResult::NotInPaint:        return "NotInPaint";
        case LScanoutResult::NoBuffer:          return "NoBuffer";
        case LScanoutResult::Blacklisted:       return "Blacklisted";
        case LScanoutResult::SizeMismatch:      return "SizeMismatch";
        case LScanoutResult::Transformed:       return "Transformed";
        case LScanoutResult::Oversampling:      return "Oversampling";
        case LScanoutResult::SoftwareCursor:    return "SoftwareCursor";
        case LScanoutResult::ScreenCapture:     return "ScreenCapture";
        case LScanoutResult::NoFramebuffer:     return "NoFramebuffer";
        case LScanoutResult::FormatUnsupported: return "FormatUnsupported";
        case LScanoutResult::NoExplicitSync:    return "NoExplicitSync";
        case LScanoutResult::FenceNotSignaled:  return "FenceNotSignaled";
        case LScanoutResult::TestFailed:        return "TestFailed";
        }
        return "Unknown";
    }

    /**
     * @brief A buffer to present directly, passed to LBackendOutput::scanout().
     */
    struct LBackendScanout
    {
        /// The client's buffer
        std::shared_ptr<RImage> image;

        /// Signaled when the client finished writing it (its acquire point), or null (implicit sync)
        std::shared_ptr<RSync> acquire;

        /// The part of the buffer to present, in buffer pixels. Empty: the whole buffer.
        SkRect src {};

        /// Passed back to LOutput::LOutputPrivate::backendScanoutReleased() / backendScanoutFailed()
        UInt64 id {};
    };
}

#endif // LSCANOUT_H
