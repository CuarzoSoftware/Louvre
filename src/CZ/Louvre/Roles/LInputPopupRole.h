#ifndef LINPUTPOPUPROLE_H
#define LINPUTPOPUPROLE_H

#include <CZ/Louvre/Roles/LBaseSurfaceRole.h>
#include <CZ/skia/core/SkRect.h>

/**
 * @brief Popup of an input method, e.g. with the characters to choose from.
 *
 * Placed next to the cursor of the text field being edited (see LTextInput::cursorRect()), and only mapped while there's
 * one. It has no parent, it's in the LLayerOverlay layer, and pressing it doesn't change the keyboard focus nor dismisses
 * other popups (see LSurface::isInPopup()).
 *
 * @see LTextInput::popups()
 */
class CZ::LInputPopupRole : public LBaseSurfaceRole
{
public:
    struct Params
    {
        Protocols::InputMethod::RInputPopupSurface *resource;
        LSurface *surface;
    };

    static constexpr LFactoryObject::Type FactoryObjectType = LFactoryObject::Type::LInputPopupRole;

    /**
     * @brief Constructor of the LInputPopupRole class.
     *
     * @param params Internal parameters provided in LCompositor::createObjectRequest().
     */
    LInputPopupRole(const void *params) noexcept;

    /**
     * @brief Destructor of the LInputPopupRole class.
     *
     * Invoked after LCompositor::onAnticipatedObjectDestruction().
     */
    ~LInputPopupRole() noexcept;

    /**
     * @brief Position of the surface, in compositor coordinates.
     *
     * By default below the text cursor, or above it if it doesn't fit in the bounds(). What's out of its input region
     * doesn't count, as it may have margins for a shadow.
     *
     * #### Default Implementation
     * @snippet LInputPopupRoleDefault.cpp rolePos
     */
    SkIPoint rolePos() const override;

    /**
     * @brief The area it has to be in, in compositor coordinates.
     *
     * By default the output with the text cursor. Empty for no limits.
     *
     * #### Default Implementation
     * @snippet LInputPopupRoleDefault.cpp bounds
     */
    virtual SkIRect bounds() const;

    /**
     * @brief Updates whether it's mapped, the outputs it's in and what the client knows of its position.
     *
     * Called when the text cursor moves and when it's committed. Call it too if rolePos() changes for another reason.
     */
    void update() noexcept;

private:
    void applyCommit() noexcept override;
    SkIPoint m_lastPos { 0, 0 };
};

#endif // LINPUTPOPUPROLE_H
