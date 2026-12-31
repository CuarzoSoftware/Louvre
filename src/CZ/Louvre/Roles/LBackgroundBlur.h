#ifndef LBACKGROUNDBLUR_H
#define LBACKGROUNDBLUR_H

#include <CZ/skia/core/SkRegion.h>
#include <CZ/skia/core/SkPath.h>
#include <CZ/Louvre/LFactoryObject.h>
#include <CZ/Core/CZRRect.h>
#include <CZ/Core/CZBitset.h>
#include <CZ/Core/CZWeak.h>
#include <CZ/Core/CZColorScheme.h>
#include <CZ/skia/core/SkColor.h>
#include <list>
#include <optional>

/**
 * @brief Background blur controller for surfaces.
 *
 * This class allows configuring the background blur effect for a surface and listening to client changes. See LSurface::backgroundBlur().
 *
 * Clients request it through one of two protocols (a surface uses at most one of them):
 *
 * - **lvr_background_blur** (Louvre's): blur state, region, color scheme, clipping masks and,
 *   since version 2, the material (blur radius, saturation and tint, see Props::material) and
 *   the effect's opacity (Props::opacity).
 *   1. The `configureRequest()` is triggered, typically before the surface is mapped.
 *   2. The compositor configures the blur state.
 *   3. The client specifies the region to blur and may optionally apply an additional clipping mask.
 *   4. The client acknowledges and commits the changes, which are notified via `propsChanged()`.
 *
 * - **ext_background_effect_v1** (standard): only a blur region, no color scheme or masks. There is
 *   no configure/acknowledge handshake: `configureRequest()` is triggered when the client creates
 *   the object, and the state set with configureState() is applied right away (notified via
 *   `propsChanged()`). A client removing the effect sets an empty region (the state is unchanged).
 *
 * In both cases the blur is shown while visible(): the compositor enabled it and the region isn't
 * empty. See backgroundBlurResource() and backgroundEffectResource().
 *
 * The final blur region is determined by the intersection of the surface bounds, the region(), and the optional clipping mask.
 *
 * The compositor can modify the state and color hint configuration at any time but should always wait for the client’s acknowledgment
 * before applying the changes.
 *
 * Compositors may support different masking capabilities depending on their rendering features. Modify @ref MaskCaps to
 * advertise the supported capabilities to clients.
 *
 * @note Both globals are created by default in `LCompositor::createGlobalsRequest()` (except with the
 *       Raster graphics API). Compositors that don't render background blur should remove them, so
 *       clients don't rely on it (e.g. making their windows translucent).
 */
class CZ::LBackgroundBlur : public LFactoryObject
{
public:
    static constexpr LFactoryObject::Type FactoryObjectType = LFactoryObject::Type::LBackgroundBlur;

    /**
     * @brief Flags indicating the masks supported by the compositor.
     *
     * These flags are used in @ref MaskCaps .
     */
    enum MaskingCapabilities : UInt32
    {
        /**
         * @brief No masking capability is supported.
         */
        NoMaskCap        = 0U,

        /**
         * @brief Supports rounded rectangle masking.
         */
        RoundRectMaskCap = 1U,

        /**
         * @brief Supports masking using an SVG path.
         */
        SVGPathMaskCap   = 2U
    };

    /**
     * @brief Current masking capabilities of the compositor.
     *
     * Defines the masking features currently supported by the compositor.
     * This value should ideally be set during compositor initialization.
     *
     * Modifying this value does not affect the masking capabilities
     * announced to clients that have previously created background blur effects.
     *
     * @note This setting applies globally.
     */
    static inline CZBitset<MaskingCapabilities> MaskCaps { NoMaskCap };

    /**
     * @brief Tells clients whether background blur is available (e.g. off with "reduce transparency").
     *
     * Advertised with ext_background_effect_manager_v1's capabilities, to the managers already
     * bound and those bound later: without the blur capability, clients shouldn't count on it
     * (e.g. make their windows translucent). lvr_background_blur has no such event: configure the
     * surfaces' state (configureState()) as @ref Disabled meanwhile instead.
     *
     * `true` by default.
     */
    static void SetAvailable(bool available) noexcept;

    /// See SetAvailable().
    static bool Available() noexcept;

    /**
     * @brief Enumeration of possible blur states.
     */
    enum State
    {
        Disabled, ///< Background blur is disabled (default).
        Enabled   ///< Background blur is enabled.
    };

    /**
     * @brief Mask types.
     */
    enum MaskType
    {
        NoMask,   ///< No mask is applied (default).
        RoundRect,///< A rounded rectangle mask is applied.
        SVGPath   ///< An SVG path is used as the mask.
    };

    /**
     * @brief Flags representing the property changes in propsChanged().
     */
    enum PropChanges : UInt8
    {
        /** Indicates that the state has changed. */
        StateChanged          = static_cast<UInt8>(1) << 0,

        /** Indicates that the color hint has changed. */
        ColorSchemeChanged    = static_cast<UInt8>(1) << 1,

        /** Indicates that the region has changed. */
        RegionChanged         = static_cast<UInt8>(1) << 2,

        /** Indicates that the clipping mask has changed. */
        MaskChanged           = static_cast<UInt8>(1) << 3,

        /** Indicates that the serial has changed. */
        SerialChanged         = static_cast<UInt8>(1) << 4,

        /** Indicates that the material has changed. */
        MaterialChanged       = static_cast<UInt8>(1) << 5,

        /** Indicates that the opacity has changed. */
        OpacityChanged        = static_cast<UInt8>(1) << 6,
    };

    /**
     * @brief How the client wants its backdrop rendered (lvr_background_blur version 2).
     *
     * The backdrop is blurred, then saturated, then covered by the tint.
     */
    struct Material
    {
        /// Gaussian standard deviation in surface-local logical units (like CSS `blur()`), >= 0.
        Float32 radius { 0.f };

        /// Saturation multiplier: 1 unchanged, 0 grayscale (like CSS `saturate()`), >= 0.
        Float32 saturation { 1.f };

        /// Unpremultiplied tint drawn over the saturated backdrop, its alpha being the opacity.
        SkColor4f tint { 0.f, 0.f, 0.f, 0.f };

        bool operator==(const Material &other) const noexcept
        {
            return radius == other.radius && saturation == other.saturation && tint == other.tint;
        }
    };

    /**
     * @brief Represents a configuration sent to the client.
     */
    struct Configuration
    {
        State state { Disabled };        ///< The desired blur state
        UInt32 serial { 0 };             ///< The serial number associated with the configuration
    };

    /**
     * @brief Properties.
     */
    struct Props
    {
        /**
         * @brief The current blur state.
         */
        State state { Disabled };

        /**
         * @brief The current blur color hint.
         */
        CZColorScheme colorScheme { CZColorScheme::Unknown };

        /**
         * @brief The current mask type.
         */
        MaskType maskType { NoMask };

        /**
         * @brief Region in local surface coordinates to be blurred.
         *
         * It is guaranteed that the region does not extend beyond the surface bounds.
         */
        SkRegion region { SkRegion() };

        /**
         * @brief Returns the current rounded rectangle mask, if the mask type is set to @ref RoundRect .
         *
         * The rounded rectangle is guaranteed to be valid, but it may extend beyond the surface bounds.
         *
         * If the compositor does not support rounded rectangle masks, it should remove the @ref RoundRectMaskCap
         * from @ref MaskCaps to prevent clients from using it.
         */
        CZRRect roundRectMask;

        /**
         * @brief Returns the current SVG path mask, if the mask type is set to @ref SVGPath .
         *
         * Note that the path may extend beyond the surface bounds.
         *
         * @warning Louvre does not validate the SVG commands within the string. It is the
         * responsibility of the caller to ensure the SVG path is valid.
         *
         * If the compositor does not support SVG path masks, it should remove the @ref SVGPathMaskCap
         * from @ref MaskCaps to prevent clients from using it.
         */
        SkPath svgPathMask;

        /**
         * @brief The material requested by the client, or `std::nullopt` to let the compositor choose.
         *
         * Always `std::nullopt` with ext_background_effect_v1 and lvr_background_blur version 1.
         * The values are validated (non-negative) but not clamped.
         */
        std::optional<Material> material;

        /**
         * @brief Opacity of the whole effect requested by the client, in [0, 1].
         *
         * Clients fade it along with their content (lvr_background_blur version 2). Always 1 with
         * ext_background_effect_v1 and lvr_background_blur version 1.
         */
        Float32 opacity { 1.f };

        /**
         * @brief Returns the last acknowledged configuration serial.
         */
        UInt32 serial { 0 };

        /**
         * @brief Indicates whether the blur region is empty.
         *
         * Equivalent to `region().empty()`.
         */
        bool isEmpty { true };

        /**
         * @brief Indicates whether the blur region covers the entire surface.
         *
         * Returns `true` if region() contains a single rectangle matching the current surface bounds.
         */
        bool isFullSize { false };
    };

    /**
     * @brief Constructor.
     *
     * @param params Internal parameters provided in LCompositor::createObjectRequest().
     */
    LBackgroundBlur(const void *params) noexcept;

    /**
     * @brief Destructor.
     */
    ~LBackgroundBlur() noexcept = default;

    /**
     * @brief Handle to the `lvr_background_blur` resource wrapper.
     *
     * @returns `nullptr` if the protocol is not used by the surface
     */
    Protocols::BackgroundBlur::RBackgroundBlur *backgroundBlurResource() const noexcept;

    /**
     * @brief Handle to the `ext_background_effect_surface_v1` resource wrapper.
     *
     * The ext_background_effect_v1 protocol drives the same properties as the
     * lvr_background_blur protocol (only the region), without a configure/acknowledge
     * handshake: configureState() is applied right away.
     *
     * @returns `nullptr` if the protocol is not used by the surface
     */
    Protocols::BackgroundEffect::RBackgroundEffect *backgroundEffectResource() const noexcept;

    /**
     * @brief Indicates whether the surface uses a background effect protocol.
     *
     * `true` when either the lvr_background_blur or the
     * ext_background_effect_v1 protocol has a resource attached to the surface.
     *
     * @note If the client stops using the protocol, props() reverts to the default values, triggering propsChanged() when applicable.
     */
    bool supported() const noexcept { return backgroundBlurResource() != nullptr || backgroundEffectResource() != nullptr; };

    /**
     * @brief Returns the last sent configuration parameters.
     *
     * If the serial is equal to the current serial(), it means there is no pending configuration.
     */
    const Configuration &pendingConfiguration() const noexcept { return m_pendingConfiguration; };

    /**
     * @brief The current properties (acknowledged by the client).
     *
     * The property values can also be accessed directly via aliases such as state(), colorHint(), maskType(), etc.
     */
    const Props &props() const noexcept { return m_props[m_currentPropsIndex]; };

    /**
     * @brief Indicates whether the blur effect should be displayed.
     *
     * The effect should be applied when the client has acknowledged an @ref Enabled state
     * and the blur region() is not empty.
     */
    bool visible() const noexcept { return props().state && !props().isEmpty; };

    /**
     * @brief Sets the blur state.
     *
     * The configuration is immediately stored in pendingConfiguration().
     *
     * - **lvr_background_blur**: asynchronous. The client is notified and the current state
     *   is kept until it acknowledges the change (notified via propsChanged()).
     * - **ext_background_effect_v1**: no handshake, the state is applied right away (propsChanged()
     *   is called from here if it changed).
     *
     * If blur is not supported() calling this function is a no-op.
     */
    void configureState(State state) noexcept;

    /**
     * @brief Triggered when the client creates a background blur resource for the surface.
     *
     * Either protocol (see backgroundBlurResource() and backgroundEffectResource()).
     * The compositor should respond by configuring both the blur state and color hint.
     * If no configuration is explicitly sent, Louvre will automatically apply
     * the current pending configuration values, which default to @ref Disabled for the state
     * and CZColorScheme::Unknown for the color hint.
     *
     * #### Default implementation
     * @snippet LBackgroundBlurDefault.cpp configureRequest
     */
    virtual void configureRequest();

    /**
     * @brief Notifies changes of the current properties.
     *
     * Triggered when the client acknowledges and commits a configuration,
     * or when it requests a change.
     *
     * @param changes   A bitset indicating which properties have changed.
     * @param prevProps The state of the properties before the change.
     *
     * #### Default implementation
     * @snippet LBackgroundBlurDefault.cpp propsChanged
     */
    virtual void propsChanged(CZBitset<PropChanges> changes, const Props &prevProps);

    /**
     * @brief Retrieves the associated surface.
     */
    LSurface *surface() const noexcept { return &m_surface; };
private:
    friend class LCompositor;
    friend class LSurface;
    friend class Protocols::BackgroundBlur::RBackgroundBlur;
    friend class Protocols::BackgroundEffect::RBackgroundEffect;
    friend class Protocols::Wayland::RWlSurface;

    enum Flags : UInt8
    {
        HasStateToSend       = static_cast<UInt8>(1) << 0,
        SchemeModified       = static_cast<UInt8>(1) << 1,
        RegionModified       = static_cast<UInt8>(1) << 2,
        MaskModified         = static_cast<UInt8>(1) << 3,
        Destroyed            = static_cast<UInt8>(1) << 4,
        MaterialModified     = static_cast<UInt8>(1) << 5,
        OpacityModified      = static_cast<UInt8>(1) << 6,
    };

    Props &currentProps() noexcept
    {
        return m_props[m_currentPropsIndex];
    }

    Props &pendingProps() noexcept
    {
        return m_props[1 - m_currentPropsIndex];
    }

    void handleCommit(bool sizeChanged) noexcept;
    void fullPropsUpdate(bool sizeChanged) noexcept;
    void sendPendingConfiguration() noexcept;
    void updateSerial() noexcept;
    void reset() noexcept;
    void applyStateNow(State state) noexcept; // ext_background_effect_v1 (no handshake)

    LSurface &m_surface;
    CZWeak<Protocols::BackgroundBlur::RBackgroundBlur> m_backgroundBlurRes;
    CZWeak<Protocols::BackgroundEffect::RBackgroundEffect> m_backgroundEffectRes;
    CZBitset<Flags> m_flags;
    Props m_props[2];
    UInt8 m_currentPropsIndex { 0 };
    Configuration m_pendingConfiguration;
    std::list<Configuration> m_sentConfigurations;
};

#endif // LBACKGROUNDBLUR_H
