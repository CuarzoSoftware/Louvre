#include <CZ/Louvre/Protocols/XdgShell/RXdgSurface.h>
#include <CZ/Louvre/Protocols/XdgShell/RXdgPopup.h>
#include <CZ/Louvre/Protocols/XdgShell/xdg-shell.h>
#include <CZ/Louvre/Private/LPopupRolePrivate.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>
#include <CZ/Louvre/Private/LPointerPrivate.h>
#include <CZ/Louvre/Roles/LPositioner.h>
#include <CZ/Louvre/Roles/LLayerRole.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Seat/LOutput.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/Seat/LPointer.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Core/CZTime.h>
#include <CZ/skia/core/SkRect.h>

using namespace CZ;

struct Config
{
    const LPopupRole *popup;
    SkIRect finalRect { SkIRect::MakeEmpty() };
    SkIPoint parentPos { SkIPoint::Make(0, 0) };
    LPositioner::Gravity gravity;
    LPositioner::Anchor anchor;
    SkIPoint anchorOrigin { SkIPoint::Make(0, 0) };
    SkIPoint popupOrigin { SkIPoint::Make(0, 0) };
    SkIPoint slide { SkIPoint::Make(0, 0) };
    SkIPoint offset { SkIPoint::Make(0, 0) };
};

static void invertAnchor(LPositioner::Anchor &anchor, bool x, bool y) noexcept
{
    if (x)
    {
        if (anchor == LPositioner::AnchorLeft)
            anchor = LPositioner::AnchorRight;
        else if (anchor == LPositioner::AnchorRight)
            anchor = LPositioner::AnchorLeft;
        else if (anchor == LPositioner::AnchorTopLeft)
            anchor = LPositioner::AnchorTopRight;
        else if (anchor == LPositioner::AnchorTopRight)
            anchor = LPositioner::AnchorTopLeft;
        else if (anchor == LPositioner::AnchorBottomLeft)
            anchor = LPositioner::AnchorBottomRight;
        else if (anchor == LPositioner::AnchorBottomRight)
            anchor = LPositioner::AnchorBottomLeft;
    }

    if (y)
    {
        if (anchor == LPositioner::AnchorTop)
            anchor = LPositioner::AnchorBottom;
        else if (anchor == LPositioner::AnchorBottom)
            anchor = LPositioner::AnchorTop;
        else if (anchor == LPositioner::AnchorTopLeft)
            anchor = LPositioner::AnchorBottomLeft;
        else if (anchor == LPositioner::AnchorBottomLeft)
            anchor = LPositioner::AnchorTopLeft;
        else if (anchor == LPositioner::AnchorTopRight)
            anchor = LPositioner::AnchorBottomRight;
        else if (anchor == LPositioner::AnchorBottomRight)
            anchor = LPositioner::AnchorTopRight;
    }
}

static void invertGravity(LPositioner::Gravity &gravity, bool x, bool y) noexcept
{
    if (x)
    {
        if (gravity == LPositioner::GravityLeft)
            gravity = LPositioner::GravityRight;
        else if (gravity == LPositioner::GravityRight)
            gravity = LPositioner::GravityLeft;
        else if (gravity == LPositioner::GravityTopLeft)
            gravity = LPositioner::GravityTopRight;
        else if (gravity == LPositioner::GravityTopRight)
            gravity = LPositioner::GravityTopLeft;
        else if (gravity == LPositioner::GravityBottomLeft)
            gravity = LPositioner::GravityBottomRight;
        else if (gravity == LPositioner::GravityBottomRight)
            gravity = LPositioner::GravityBottomLeft;
    }

    if (y)
    {
        if (gravity == LPositioner::GravityTop)
            gravity = LPositioner::GravityBottom;
        else if (gravity == LPositioner::GravityBottom)
            gravity = LPositioner::GravityTop;
        else if (gravity == LPositioner::GravityTopLeft)
            gravity = LPositioner::GravityBottomLeft;
        else if (gravity == LPositioner::GravityBottomLeft)
            gravity = LPositioner::GravityTopLeft;
        else if (gravity == LPositioner::GravityTopRight)
            gravity = LPositioner::GravityBottomRight;
        else if (gravity == LPositioner::GravityBottomRight)
            gravity = LPositioner::GravityTopRight;
    }
}

// The offset too: a gap to the anchor rect is still a gap on the other side
static void flip(Config &config, bool x, bool y) noexcept
{
    invertAnchor(config.anchor, x, y);
    invertGravity(config.gravity, x, y);

    if (x)
        config.offset.fX = -config.offset.x();

    if (y)
        config.offset.fY = -config.offset.y();
}

static void updateAnchorOrigin(Config &config) noexcept
{
    switch(config.anchor) {
    case LPositioner::Anchor::NoAnchor:
        config.anchorOrigin.fX = config.popup->positioner().anchorRect().width()/2;
        config.anchorOrigin.fY = config.popup->positioner().anchorRect().height()/2;
        break;
    case LPositioner::AnchorTop:
        config.anchorOrigin.fX = config.popup->positioner().anchorRect().width()/2;
        config.anchorOrigin.fY = 0;
        break;
    case LPositioner::AnchorBottom:
        config.anchorOrigin.fX = config.popup->positioner().anchorRect().width()/2;
        config.anchorOrigin.fY = config.popup->positioner().anchorRect().height();
        break;
    case LPositioner::AnchorLeft:
        config.anchorOrigin.fX = 0;
        config.anchorOrigin.fY = config.popup->positioner().anchorRect().height()/2;
        break;
    case LPositioner::AnchorRight:
        config.anchorOrigin.fX = config.popup->positioner().anchorRect().width();
        config.anchorOrigin.fY = config.popup->positioner().anchorRect().height()/2;
        break;
    case LPositioner::AnchorTopLeft:
        config.anchorOrigin.fX = 0;
        config.anchorOrigin.fY = 0;
        break;
    case LPositioner::AnchorBottomLeft:
        config.anchorOrigin.fX = 0;
        config.anchorOrigin.fY = config.popup->positioner().anchorRect().height();
        break;
    case LPositioner::AnchorTopRight:
        config.anchorOrigin.fX = config.popup->positioner().anchorRect().width();
        config.anchorOrigin.fY = 0;
        break;
    case LPositioner::AnchorBottomRight:
        config.anchorOrigin.fX = config.popup->positioner().anchorRect().width();
        config.anchorOrigin.fY = config.popup->positioner().anchorRect().height();
        break;
    }
}

static void updatePopupOrigin(Config &config) noexcept
{
    switch(config.gravity) {
    case LPositioner::Gravity::NoGravity:
        config.popupOrigin.fX = config.finalRect.width()/2;
        config.popupOrigin.fY = config.finalRect.height()/2;
        break;
    case LPositioner::GravityTop:
        config.popupOrigin.fX = config.finalRect.width()/2;
        config.popupOrigin.fY = config.finalRect.height();
        break;
    case LPositioner::GravityBottom:
        config.popupOrigin.fX = config.finalRect.width()/2;
        config.popupOrigin.fY = 0;
        break;
    case LPositioner::GravityLeft:
        config.popupOrigin.fX = config.finalRect.width();
        config.popupOrigin.fY = config.finalRect.height()/2;
        break;
    case LPositioner::GravityRight:
        config.popupOrigin.fX = 0;
        config.popupOrigin.fY = config.finalRect.height()/2;
        break;
    case LPositioner::GravityTopLeft:
        config.popupOrigin.fX = config.finalRect.width();
        config.popupOrigin.fY = config.finalRect.height();
        break;
    case LPositioner::GravityBottomLeft:
        config.popupOrigin.fX = config.finalRect.width();
        config.popupOrigin.fY = 0;
        break;
    case LPositioner::GravityTopRight:
        config.popupOrigin.fX = 0;
        config.popupOrigin.fY = config.finalRect.height();
        break;
    case LPositioner::GravityBottomRight:
        config.popupOrigin.fX = 0;
        config.popupOrigin.fY = 0;
        break;
    }
}

static void updatefinalRectPos(Config &config) noexcept
{
    const SkIPoint finalPos =
        config.parentPos +
        config.anchorOrigin -
        config.popupOrigin +
        config.slide +
        config.popup->positioner().anchorRect().topLeft() +
        config.offset;

    config.finalRect.offsetTo(finalPos.x(), finalPos.y());
}

CZBitset<CZEdge> LPopupRole::constrainedEdges(const SkIRect &rect) const noexcept
{
    CZBitset<CZEdge> edges;

    if (bounds().width() > 0)
    {
        if (rect.x() < bounds().x())
            edges.add(CZEdgeLeft);

        if (rect.right() > bounds().right())
            edges.add(CZEdgeRight);
    }

    if (bounds().height() > 0)
    {
        if (rect.y() < bounds().y())
            edges.add(CZEdgeTop);

        if (rect.bottom() > bounds().bottom())
            edges.add(CZEdgeBottom);
    }

    return edges;
}

static void updateConfig(Config &conf) noexcept
{
    updateAnchorOrigin(conf);
    updatePopupOrigin(conf);
    updatefinalRectPos(conf);
}

SkIRect LPopupRole::calculateUnconstrainedRect(const SkIPoint *futureParentPos) const noexcept
{
    Config conf;
    conf.popup = this;
    conf.anchor = positioner().anchor();
    conf.gravity = positioner().gravity();
    conf.offset = positioner().offset();
    conf.finalRect.setSize(positioner().size());

    if (futureParentPos)
        conf.parentPos = *futureParentPos;
    else
    {
        conf.parentPos = surface()->parent()->rolePos();

        if (surface()->parent()->toplevel())
            conf.parentPos += surface()->parent()->toplevel()->windowGeometry().topLeft();
        else if (surface()->parent()->popup())
            conf.parentPos += surface()->parent()->popup()->windowGeometry().topLeft();
    }

    updateConfig(conf);

    CZBitset<CZEdge> constrained { constrainedEdges(conf.finalRect) };

    if (constrained == 0)
        goto final;

    // Handle X axis
    if (constrained.has(CZEdgeLeft | CZEdgeRight))
    {
        if (positioner().constraintAdjustments().has(LPositioner::FlipX))
        {
            flip(conf, true, false);
            updateConfig(conf);
            constrained = constrainedEdges(conf.finalRect);

            if (constrained == 0)
                goto final;
            else if (!constrained.has(CZEdgeLeft | CZEdgeRight))
                goto handleYAxis;
            else
            {
                // Revert
                flip(conf, true, false);
                updateConfig(conf);
                constrained = constrainedEdges(conf.finalRect);
            }
        }

        if (positioner().constraintAdjustments().has(LPositioner::SlideX) && !constrained.hasAll(CZEdgeLeft | CZEdgeRight))
        {
            if (constrained.has(CZEdgeLeft))
                conf.slide.fX = bounds().x() - conf.finalRect.x();
            else
                conf.slide.fX = bounds().right() - conf.finalRect.right();

            updateConfig(conf);
            constrained = constrainedEdges(conf.finalRect);

            if (constrained == 0)
                goto final;
            else if (!constrained.has(CZEdgeLeft | CZEdgeRight))
                goto handleYAxis;
            else
            {
                // Revert
                conf.slide.fX = 0;
                updateConfig(conf);
                constrained = constrainedEdges(conf.finalRect);
            }
        }

        if (positioner().constraintAdjustments().has(LPositioner::ResizeX))
        {
            if (positioner().constraintAdjustments().has(LPositioner::SlideX))
            {
                conf.finalRect.fRight = conf.finalRect.fLeft + bounds().width();
                conf.slide.fX = bounds().x() - conf.finalRect.x();
            }
            else if (constrained.has(CZEdgeRight))
            {
                conf.finalRect.fRight = bounds().right();
            }

            updateConfig(conf);
        }
    }

    handleYAxis:

    if (constrained.has(CZEdgeTop | CZEdgeBottom))
    {
        if (positioner().constraintAdjustments().has(LPositioner::FlipY))
        {
            flip(conf, false, true);
            updateConfig(conf);
            constrained = constrainedEdges(conf.finalRect);

            if (!constrained.has(CZEdgeTop | CZEdgeBottom))
                goto final;
            else
            {
                // Revert
                flip(conf, false, true);
                updateConfig(conf);
                constrained = constrainedEdges(conf.finalRect);
            }
        }

        if (positioner().constraintAdjustments().has(LPositioner::SlideY) && !constrained.hasAll(CZEdgeTop | CZEdgeBottom))
        {
            if (constrained.has(CZEdgeTop))
                conf.slide.fY = bounds().y() - conf.finalRect.y();
            else // Bottom
                conf.slide.fY = bounds().bottom() - conf.finalRect.bottom();

            updateConfig(conf);
            constrained = constrainedEdges(conf.finalRect);

            if (!constrained.has(CZEdgeTop | CZEdgeBottom))
                goto final;
            else
            {
                // Revert
                conf.slide.fY = 0;
                updateConfig(conf);
                constrained = constrainedEdges(conf.finalRect);
            }
        }

        if (positioner().constraintAdjustments().has(LPositioner::ResizeY))
        {
            if (positioner().constraintAdjustments().has(LPositioner::SlideY))
            {
                conf.finalRect.fBottom = conf.finalRect.fTop + bounds().height();
                conf.slide.fY = bounds().y() - conf.finalRect.y();
            }
            else if (constrained.has(CZEdgeBottom))
            {
                conf.finalRect.fBottom = bounds().bottom();
            }

            updateConfig(conf);
        }
    }


    final:
    conf.finalRect.offset(-conf.parentPos);
    return conf.finalRect;
}

LPopupRole::LPopupRole(const void *params) noexcept :
    LBaseSurfaceRole(FactoryObjectType,
        static_cast<const LPopupRole::Params*>(params)->popup,
        static_cast<const LPopupRole::Params*>(params)->surface,
        LSurface::Role::Popup),
    m_positioner(*static_cast<const LPopupRole::Params*>(params)->positioner)
{

}

LPopupRole::~LPopupRole() noexcept
{
    validateDestructor();
    notifyDestruction();
}

const LPopupRole::Configuration *LPopupRole::findConfiguration(UInt32 serial) const noexcept
{
    for (auto &conf : m_sentConfs)
        if (conf.serial == serial)
            return &conf;

    if (m_pendingConfiguration.serial == serial)
        return &m_pendingConfiguration;
    if (m_lastACKConfiguration.serial == serial)
        return &m_lastACKConfiguration;

    return nullptr;
}

bool LPopupRole::isTopmostPopup() const noexcept
{
    return !surface()->parent() || !surface()->parent()->popup();
}

void LPopupRole::setExclusiveOutput(LOutput *output) noexcept
{
    m_exclusiveOutput.reset(output);
}

void LPopupRole::configureRect(const SkIRect &rect) const noexcept
{
    auto &res { *static_cast<XdgShell::RXdgPopup*>(resource()) };

    if (!res.xdgSurfaceRes())
        return;

    if (!m_flags.has(CanBeConfigured))
        return;

    if (!m_flags.has(HasConfigurationToSend))
    {
        m_flags.add(HasConfigurationToSend);
        m_pendingConfiguration.serial = CZTime::NextSerial();
    }

    m_pendingConfiguration.rect.setXYWH(
        rect.x(),
        rect.y(),
        rect.width() < 0 ? 0 : rect.width(),
        rect.height() < 0 ? 0 : rect.height());
}

void LPopupRole::dismiss() noexcept
{
    for (auto it = m_childPopups.rbegin(); it != m_childPopups.rend(); it++)
        (*it)->dismiss();

    if (m_flags.has(Dismissed))
        return;

    m_flags.add(Dismissed);
    m_pendingGrab.reset();

    auto *res { static_cast<XdgShell::RXdgPopup*>(resource()) };
    res->popupDone();
    surface()->imp()->setKeyboardGrabToParent();
    surface()->imp()->setMapped(false);

}

void LPopupRole::cacheCommit() noexcept
{
    m_pending.windowGeometry = xdgSurfaceResource()->m_windowGeometry;
    m_pending.windowGeometrySet = xdgSurfaceResource()->m_windowGeometrySet;

    if (surface()->isLocked())
        m_cache.emplace_back(std::shared_ptr<State>(new State(m_pending)));
}

void LPopupRole::applyCommit() noexcept
{
    std::shared_ptr<State> pendingCache;
    State *pending;

    if (m_cache.empty())
        pending = &m_pending;
    else
    {
        pendingCache = m_cache.front();
        pending = pendingCache.get();
        m_cache.pop_front();
    }

    if (m_flags.has(Dismissed))
        return;

    if (!surface()->parent())
    {
        xdgSurfaceResource()->postError(XDG_WM_BASE_ERROR_INVALID_POPUP_PARENT, "The popup has no parent");
        return;
    }

    // Configure request
    if (m_flags.has(HasPendingInitialConf))
    {
        if (surface()->bufferResource())
        {
            resource()->postError(XDG_SURFACE_ERROR_UNCONFIGURED_BUFFER, "Attaching a buffer to an unconfigured surface");
            return;
        }

        m_flags.remove(HasPendingInitialConf);
        m_flags.add(CanBeConfigured);
        configureRequest();

        if (!m_flags.has(HasConfigurationToSend))
            configureRect(calculateUnconstrainedRect());

        return;
    }

    // Request unmap
    if (surface()->mapped() && (!surface()->hasBuffer() || !surface()->parent()))
    {
        dismiss();
        return;
    }

    applyState(pending);

    // Request map
    if (!surface()->mapped() && surface()->hasBuffer() && surface()->parent() && surface()->parent()->mapped())
    {
        surface()->imp()->setMapped(true);

        // Grab requested before mapping (clients must request it before the first commit)
        if (m_pendingGrab && surface()->mapped())
        {
            const auto event { std::move(m_pendingGrab) };
            grabKeyboardRequest(*event);

            if (seat()->keyboard()->grab() != surface())
                dismiss();
        }
    }
}

void LPopupRole::applyState(State *pending) noexcept
{
    if (!pending->windowGeometrySet)
        pending->windowGeometry = XdgShell::RXdgSurface::CalculateGeometryWithSubsurfaces(surface());

    CZBitset<Changes> changesToNotify;

    if (m_current.windowGeometry != pending->windowGeometry)
        changesToNotify.add(WindowGeometryChanged);

    if (m_current.localPos != pending->localPos)
        changesToNotify.add(LocalPosChanged);

    if (m_current.serial != pending->serial)
        changesToNotify.add(SerialChanged);

    if (changesToNotify.get() == 0)
        return;

    const auto prev { m_current };
    m_current = *pending;
    stateChanged(0, prev);
}

bool LPopupRole::setParent(LSurface *parent) noexcept
{
    if (parent)
    {
        assert(!surface()->parent());

        if (auto *p = parent->toplevel())
        {
            p->m_childPopups.emplace_back(this);
            m_parentLink = std::prev(p->m_childPopups.end());
        }
        else if (auto *p = parent->popup())
        {
            p->m_childPopups.emplace_back(this);
            m_parentLink = std::prev(p->m_childPopups.end());
        }
        else if (auto *p = parent->layerRole())
        {
            p->m_childPopups.emplace_back(this);
            m_parentLink = std::prev(p->m_childPopups.end());
        }
        else
            abort();

        surface()->imp()->setParent(parent);
    }
    else
    {
        parent = surface()->parent();

        if (!parent)
            return true;

        if (auto *p = parent->toplevel())
        {
            p->m_childPopups.erase(m_parentLink);
        }
        else if (auto *p = parent->popup())
        {
            p->m_childPopups.erase(m_parentLink);
        }
        else if (auto *p = parent->layerRole())
        {
            p->m_childPopups.erase(m_parentLink);
        }

        surface()->imp()->setParent(nullptr);
    }

    return true;
}

void LPopupRole::sendPendingConfiguration() noexcept
{
    if (!m_flags.has(HasConfigurationToSend))
        return;

    m_flags.remove(HasConfigurationToSend);

    if (m_flags.has(HasPendingReposition))
    {
        m_flags.remove(HasPendingReposition);
        xdgPopupResource()->repositioned(m_repositionToken);
    }

    xdgPopupResource()->configure(m_pendingConfiguration.rect);
    xdgSurfaceResource()->configure(m_pendingConfiguration.serial);
    m_sentConfs.emplace_back(m_pendingConfiguration);
}

XdgShell::RXdgPopup *LPopupRole::xdgPopupResource() const noexcept
{
    return static_cast<XdgShell::RXdgPopup*>(resource());
}

XdgShell::RXdgSurface *LPopupRole::xdgSurfaceResource() const noexcept
{
    return xdgPopupResource()->xdgSurfaceRes();
}
