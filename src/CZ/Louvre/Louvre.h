#ifndef LNAMESPACES_H
#define LNAMESPACES_H

#include <CZ/Core/Cuarzo.h>
#include <CZ/Louvre/Protocols/Wayland/wayland.h>
#include <memory>

#define LOUVRE_MAX_SURFACE_SIZE 1080 * 100

/* Protocol Global Versions */
#define LOUVRE_FRACTIONAL_SCALE_MANAGER_VERSION 1
#define LOUVRE_WL_COMPOSITOR_VERSION 6
#define LOUVRE_WL_DATA_DEVICE_MANAGER_VERSION 3
#define LOUVRE_WL_SEAT_VERSION 9
#define LOUVRE_WL_OUTPUT_VERSION 4
#define LOUVRE_WL_SUBCOMPOSITOR_VERSION 1
#define LOUVRE_XDG_ACTIVATION_VERSION 1
#define LOUVRE_XDG_WM_BASE_VERSION 6
#define LOUVRE_XDG_DECORATION_MANAGER_VERSION 1
#define LOUVRE_XDG_FOREIGN_V2_VERSION 1
#define LOUVRE_XDG_FOREIGN_V1_VERSION 1
#define LOUVRE_IMAGE_COPY_CAPTURE_MANAGER_VERSION 1
#define LOUVRE_XDG_OUTPUT_MANAGER_VERSION 3
#define LOUVRE_PRESENTATION_VERSION 2
#define LOUVRE_LINUX_DMA_BUF_VERSION 5
#define LOUVRE_VIEWPORTER_VERSION 1
#define LOUVRE_GAMMA_CONTROL_MANAGER_VERSION 1
#define LOUVRE_TEARING_CONTROL_MANAGER_VERSION 1
#define LOUVRE_RELATIVE_POINTER_MANAGER_VERSION 1
#define LOUVRE_POINTER_GESTURES_VERSION 3
#define LOUVRE_SESSION_LOCK_MANAGER_VERSION 1
#define LOUVRE_POINTER_CONSTRAINTS_VERSION 1
#define LOUVRE_SCREEN_COPY_MANAGER_VERSION 3
#define LOUVRE_OUTPUT_IMAGE_CAPTURE_SOURCE_MANAGER 1
#define LOUVRE_FOREIGN_TOPLEVEL_IMAGE_CAPTURE_SOURCE_MANAGER 1
#define LOUVRE_LAYER_SHELL_VERSION 5
#define LOUVRE_FOREIGN_TOPLEVEL_MANAGER_VERSION 4
#define LOUVRE_FOREIGN_TOPLEVEL_LIST_VERSION 1
#define LOUVRE_SINGLE_PIXEL_BUFFER_MANAGER_VERSION 1
#define LOUVRE_CONTENT_TYPE_MANAGER_VERSION 1
#define LOUVRE_IDLE_NOTIFIER_VERSION 1
#define LOUVRE_XDG_SYSTEM_BELL_VERSION 1
#define LOUVRE_IDLE_INHIBIT_MANAGER_VERSION 1
#define LOUVRE_DRM_LEASE_DEVICE_VERSION 1
#define LOUVRE_WLR_OUTPUT_MANAGER_VERSION 4
#define LOUVRE_SVG_PATH_MANAGER_VERSION 1
#define LOUVRE_BACKGROUND_BLUR_MANAGER_VERSION 2
#define LOUVRE_BACKGROUND_EFFECT_MANAGER_VERSION 1
#define LOUVRE_PRIVATE_HANDLE_MANAGER_VERSION 1
#define LOUVRE_APP_MENU_MANAGER_VERSION 1
#define LOUVRE_INVISIBLE_REGION_MANAGER_VERSION 1
#define LOUVRE_CURSOR_SHAPE_MANAGER_VERSION 2
#define LOUVRE_TABLET_MANAGER_VERSION 2
#define LOUVRE_TEXT_INPUT_MANAGER_VERSION 2
#define LOUVRE_INPUT_METHOD_MANAGER_VERSION 1
#define LOUVRE_VIRTUAL_KEYBOARD_MANAGER_VERSION 1
#define LOUVRE_WL_DRM_VERSION 2
#define LOUVRE_DRM_SYNC_OBJ_MANAGER_VERSION 1

#define CAT(x, y) CAT_(x, y)
#define CAT_(x, y) x ## y

#define LPRIVATE_CLASS(class_name) \
    class class_name::CAT(class_name,Private){ \
        public: \
        CAT(class_name,Private)() = default; \
        ~CAT(class_name,Private)() = default; \
        CAT(class_name,Private)(const CAT(class_name,Private)&) = delete; \
        CAT(class_name,Private) &operator=(const CAT(class_name,Private)&) = delete;

#define LPRIVATE_CLASS_NO_COPY(class_name) \
class class_name::CAT(class_name,Private){ \
    public: \
    CAT(class_name,Private)(const CAT(class_name,Private)&) = delete; \
        CAT(class_name,Private) &operator=(const CAT(class_name,Private)&) = delete;

#define LPRIVATE_IMP(class_name) \
    class CAT(class_name,Private); \
    inline CAT(class_name,Private) *imp() const {return m_imp;}; \
    private: \
    CAT(class_name,Private) *m_imp = nullptr;

#define LPRIVATE_IMP_UNIQUE(class_name) \
    class CAT(class_name,Private); \
    inline CAT(class_name,Private) *imp() const {return m_imp.get();}; \
    private: \
        friend class std::unique_ptr<CAT(class_name,Private)>;\
        std::unique_ptr<CAT(class_name,Private)> m_imp;

#define LPRIVATE_INIT_UNIQUE(class_name) \
    m_imp(std::make_unique<CAT(class_name,Private)>())

/**
 * @brief Namespaces
 */
namespace CZ
{
    class LObject;
    class LFactoryObject;
    class LGlobal;
    class LClient;
    class LCompositor;
    class LResource;
    class LSurface;
    class LSurfaceLock;
    class LDMAFeedback;
    class LLauncher;
    class LExclusiveZone;
    struct LMargins;

    // Buffers
    class LDMABuffer;
    class LSinglePixelBuffer;

    // Manager
    class LForeignToplevelController;
    class LSessionLockManager;
    class LActivationTokenManager;
    class LImageCaptureManager;
    class LImageCaptureSession;
    class LImageCaptureFrame;
    class LActivationToken;
    class LIdleListener;
    class LBackgroundBlur;

    // Events
    class LSurfaceCommitEvent;
    class LSurfaceUnlockEvent;

    // Seat
    class LSeat;
    class LPointer;
    class LKeyboard;
    class LTouch;
    class LTouchPoint;
    class LTablet;
    class LTabletTool;
    class LTabletPad;
    class LTextInput;
    class LDND;
    class LDNDSession;
    class LClipboard;
    class LOutput;
    class LOutputMode;

    // Roles
    class LBaseSurfaceRole;
    class LCursorRole;
    class LDNDIconRole;
    class LPopupRole;
    class LPositioner;
    class LSubsurfaceRole;
    class LSessionLockRole;
    class LLayerRole;
    class LInputPopupRole;
    class LToplevelRole;
    class LToplevelResizeSession;
    class LToplevelMoveSession;

    // Cursor
    class LCursor;
    class LCursorSource;
    class LShapeCursorSource;
    class LImageCursorSource;
    class LRoleCursorSource;

    /// @brief 24 bits Wayland float
    typedef wl_fixed_t      Float24;

    // Backend
    class LBackend;
    class LBackendOutput;
    class LDRMBackend;
    class LLibinputTablet;
    class LWaylandBackend;
    class LOffscreenBackend;

    enum class LBackendId
    {
        DRM,
        Wayland,
        Offscreen,
        User
    };

    /**
     * @brief Image capture source type
     */
    enum class LImageCaptureSourceType : UInt32
    {
        Output,         ///< LOutput
        ForeignToplevel ///< LToplevelRole
    };

    namespace Protocols
    {
        namespace Wayland
        {
            class GCompositor;
            class GSubcompositor;
            class GSeat;
            class GDataDeviceManager;
            class GOutput;

            class RWlSurface;
            class RRegion;
            class RPointer;
            class RKeyboard;
            class RTouch;
            class RDataDevice;
            class RDataSource;
            class RDataOffer;
            class RSubsurface;
        }

        namespace XdgActivation
        {
            class GXdgActivation;

            class RXdgActivationToken;
        };

        namespace XdgShell
        {
            class GXdgWmBase;

            class RXdgPositioner;
            class RXdgSurface;
            class RXdgToplevel;
            class RXdgPopup;
        };

        namespace XdgDecoration
        {
            class GXdgDecorationManager;

            class RXdgToplevelDecoration;
        };

        namespace XdgForeign
        {
            class GXdgExporterV2;
            class RXdgExportedV2;
            class GXdgImporterV2;
            class RXdgImportedV2;

            class GXdgExporterV1;
            class RXdgExportedV1;
            class GXdgImporterV1;
            class RXdgImportedV1;

            class RXdgExportedBase;
            class RXdgImportedBase;
        };

        namespace XdgOutput
        {
            class GXdgOutputManager;

            class RXdgOutput;
        }

        namespace PresentationTime
        {
            class GPresentation;

            class RPresentationFeedback;
        };

        namespace LinuxDMABuf
        {
            class GZwpLinuxDmaBufV1;

            class RZwpLinuxBufferParamsV1;
            class RZwpLinuxDmaBufFeedbackV1;
        };

        namespace Viewporter
        {
            class GViewporter;

            class RViewport;
        };

        namespace FractionalScale
        {
            class GFractionalScaleManager;

            class RFractionalScale;
        };

        namespace GammaControl
        {
            class GZwlrGammaControlManagerV1;

            class RZwlrGammaControlV1;
        };

        namespace TearingControl
        {
            class GTearingControlManager;

            class RTearingControl;
        };

        namespace PointerGestures
        {
            class GPointerGestures;

            class RGestureSwipe;
            class RGesturePinch;
            class RGestureHold;
        };

        namespace Tablet
        {
            class GTabletManager;

            class RTabletSeat;
            class RTablet;
            class RTabletTool;
            class RTabletPad;
            class RTabletPadGroup;
            class RTabletPadRing;
            class RTabletPadStrip;
            class RTabletPadDial;
        };

        namespace TextInput
        {
            class GTextInputManager;

            class RTextInput;
        };

        namespace InputMethod
        {
            class GInputMethodManager;

            class RInputMethod;
            class RInputPopupSurface;
            class RInputMethodKeyboardGrab;
        };

        namespace VirtualKeyboard
        {
            class GVirtualKeyboardManager;

            class RVirtualKeyboard;
        };

        namespace RelativePointer
        {
            class GRelativePointerManager;

            class RRelativePointer;
        };

        namespace SessionLock
        {
            class GSessionLockManager;

            class RSessionLock;
            class RSessionLockSurface;
        };

        namespace ImageCaptureSource
        {
            class GOutputImageCaptureSourceManager;
            class GForeignToplevelImageCaptureSourceManager;

            class RImageCaptureSource;
        }

        namespace ImageCopyCapture
        {
            class GImageCopyCaptureManager;
            class RImageCopyCaptureSession;
            class RImageCopyCaptureFrame;
            class RImageCopyCaptureCursorSession;
        }

        namespace PointerConstraints
        {
            class GPointerConstraints;

            class RLockedPointer;
            class RConfinedPointer;
        };

        namespace LayerShell
        {
            class GLayerShell;

            class RLayerSurface;
        }

        namespace ForeignToplevelManagement
        {
            class GForeignToplevelManager;

            class RForeignToplevelHandle;
        }

        namespace ForeignToplevelList
        {
            class GForeignToplevelList;

            class RForeignToplevelHandle;
        }

        namespace SinglePixelBuffer
        {
            class GWpSinglePixelBufferManagerV1;
        }

        namespace ContentType
        {
            class GWpContentTypeManagerV1;

            class RWpContentTypeV1;
        }

        namespace SystemBell
        {
            class GXdgSystemBell;
        }

        namespace IdleNotify
        {
            class GIdleNotifier;

            class RIdleNotification;
        }

        namespace IdleInhibit
        {
            class GIdleInhibitManager;

            class RIdleInhibitor;
        }

        namespace DRMLease
        {
            class GDRMLeaseDevice;

            class RDRMLeaseConnector;
            class RDRMLeaseRequest;
            class RDRMLease;
        }

        namespace WlrOutputManagement
        {
            class GWlrOutputManager;

            class RWlrOutputHead;
            class RWlrOutputMode;
            class RWlrOutputConfiguration;
            class RWlrOutputConfigurationHead;
        }

        namespace BackgroundBlur
        {
            class GBackgroundBlurManager;

            class RBackgroundBlur;
        }

        namespace BackgroundEffect
        {
            class GBackgroundEffectManager;

            class RBackgroundEffect;
        }

        namespace SvgPath
        {
            class GSvgPathManager;

            class RSvgPath;
        }

        namespace InvisibleRegion
        {
            class GInvisibleRegionManager;

            class RInvisibleRegion;
        }

        namespace PrivateHandle
        {
            class GPrivateHandleManager;
        }

        namespace AppMenu
        {
            class GAppMenuManager;

            class RAppMenu;
        }

        namespace CursorShape
        {
            class GCursorShapeManager;

            class RCursorShapeDevice;
        }

        namespace WaylandDRM
        {
            class GWlDRM;
        }

        namespace DRMSyncObj
        {
            class GDRMSyncObjManager;
            class RDRMSyncObjTimeline;
            class RDRMSyncObjSurface;
        }
    }

    /**
     * @brief Access to the single LCompositor instance that can exist per process.
     *
     * @return A pointer to the LCompositor instance or `nullptr` if not yet created.
     */
    LCompositor *compositor() noexcept;

    /**
     * @brief Gets the compositor's cursor.
     *
     * @warning Must be accessed within or after the LCompositor::initialized() or LCompositor::cursorInitialized() events.
     *
     * @return A pointer to the LCursor instance or `nullptr` if not yet initialized.
     */
    LCursor *cursor() noexcept;

    /**
     * @brief Gets the compositor's seat.
     *
     * The seat provides access to the LClipboard, LDND, LPointer, LKeyboard, LTouch, LTablet, and LOutput instances.
     *
     * @warning Must be accessed within or after the LCompositor::initialized() event.
     *
     * @return A pointer to the LSeat instance.
     */
    LSeat *seat() noexcept;

    /**
     * @brief Gets the compositor's session lock manager.
     *
     * @warning Must be accessed within or after the LCompositor::initialized() event.
     */
    LSessionLockManager *sessionLockManager() noexcept;

    /**
     * @brief Provides access to the activation token manager.
     *
     * @warning Must be accessed within or after the LCompositor::initialized() event.
     */
    LActivationTokenManager *activationTokenManager() noexcept;

    /**
     * @brief Gets the image capture manager (screenshots, screen recording and sharing).
     *
     * @see LImageCaptureManager
     */
    LImageCaptureManager *imageCaptureManager() noexcept;
};

#endif // LNAMESPACES_H
