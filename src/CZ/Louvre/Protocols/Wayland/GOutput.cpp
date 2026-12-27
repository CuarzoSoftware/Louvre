#include <CZ/Louvre/Protocols/Wayland/RWlSurface.h>
#include <CZ/Louvre/Protocols/GammaControl/RZwlrGammaControlV1.h>
#include <CZ/Louvre/Protocols/XdgOutput/RXdgOutput.h>
#include <CZ/Louvre/Protocols/Wayland/GOutput.h>
#include <CZ/Louvre/Private/LClientPrivate.h>
#include <CZ/Louvre/Private/LOutputPrivate.h>
#include <CZ/Louvre/Private/LSurfacePrivate.h>
#include <CZ/Louvre/LCompositor.h>
#include <CZ/Louvre/Seat/LOutputMode.h>
#include <CZ/Core/Utils/CZVectorUtils.h>
#include <CZ/Louvre/LGlobal.h>

using namespace Protocols::Wayland;

static const struct wl_output_interface imp
{
#if LOUVRE_WL_OUTPUT_VERSION >= 3
    .release = &GOutput::release
#endif
};

bool GOutput::Probe(CZWeak<LGlobal> **slot) noexcept
{
    CZ_UNUSED(slot)
    return true;
}

void GOutput::Bind(wl_client *client, void *output, UInt32 version, UInt32 id) noexcept
{
    LGlobal *outputGlobal { static_cast<LGlobal*>(output) };
    new GOutput((LOutput*)(outputGlobal->userData), client, version, id);
}

Int32 GOutput::MaxVersion() noexcept
{
    return LOUVRE_WL_OUTPUT_VERSION;
}

const wl_interface *GOutput::Interface() noexcept
{
    return &wl_output_interface;
}

GOutput::GOutput(LOutput *output, wl_client *client, Int32 version, UInt32 id ) noexcept :
    LResource(client, Interface(), version, id, &imp),
    m_output(output)
{
    this->client()->imp()->outputGlobals.emplace_back(this);
    sendConfiguration();
}

GOutput::~GOutput() noexcept
{
    if (output())
        CZVectorUtils::RemoveOneUnordered(client()->imp()->outputGlobals, this);
}

/******************** REQUESTS ********************/

#if LOUVRE_WL_OUTPUT_VERSION >= 3
void GOutput::release(wl_client */*client*/, wl_resource *resource) noexcept
{
    wl_resource_destroy(resource);
}
#endif

/******************** EVENTS ********************/

void GOutput::sendConfiguration() noexcept
{
    if (!output())
        return;

    geometry(
        output()->pos().x(),
        output()->pos().y(),
        output()->mmSize().width(),
        output()->mmSize().height(),
        output()->subpixel(),
        output()->manufacturer().c_str(),
        output()->model().c_str(),
        output()->transform());

    mode(
        WL_OUTPUT_MODE_CURRENT,
        output()->currentMode()->size().width(),
        output()->currentMode()->size().height(),
        output()->currentMode()->refreshRate());

    for (auto *xdgOutput : xdgOutputRes())
    {
        xdgOutput->logicalPosition(output()->pos());
        xdgOutput->logicalSize(output()->size());
    }

    if (scale(output()->imp()->scale))
    {
        if (name(output()->name().c_str()))
            description(output()->description().c_str());

        for (auto *xdgOutput : xdgOutputRes())
            if (xdgOutput->version() <= 2)
                xdgOutput->done();

        done();
    }
    else
        for (auto *xdgOutput : xdgOutputRes())
            xdgOutput->done();

    for (LSurface *surface : compositor()->surfaces())
    {
        if (surface->client() == this->client())
        {
            for (LOutput *o : surface->outputs())
            {
                if (output() == o)
                {
                    surface->surfaceResource()->enter(this);
                    surface->imp()->sendPreferredScale();
                    break;
                }
            }
        }
    }
}

void GOutput::sendPosition() noexcept
{
    if (!output())
        return;

    geometry(
        output()->pos().x(),
        output()->pos().y(),
        output()->mmSize().width(),
        output()->mmSize().height(),
        output()->subpixel(),
        output()->manufacturer().c_str(),
        output()->model().c_str(),
        output()->transform());

    for (auto *xdgOutput : xdgOutputRes())
        xdgOutput->logicalPosition(output()->pos());

    // Same order as in sendConfiguration()
    const bool hasDone { version() >= 2 };

    for (auto *xdgOutput : xdgOutputRes())
        if (!hasDone || xdgOutput->version() <= 2)
            xdgOutput->done();

    done();
}

void GOutput::geometry(Int32 x, Int32 y, Int32 physicalWidth, Int32 physicalHeight,
                       RSubpixel subpixel, const char *make, const char *model, CZTransform transform) noexcept
{
    wl_output_send_geometry(
        resource(),
        x, y,
        physicalWidth,
        physicalHeight,
        RWLSubpixel::FromReam(subpixel),
        make,
        model,
        static_cast<Int32>(transform));
}

void GOutput::mode(UInt32 flags, Int32 width, Int32 height, Int32 refresh) noexcept
{
    wl_output_send_mode(
        resource(),
        flags,
        width,
        height,
        refresh);
}

bool GOutput::done() noexcept
{
#if LOUVRE_WL_OUTPUT_VERSION >= 2
    if (version() >= 2)
    {
        wl_output_send_done(resource());
        return true;
    }
#endif
    return false;
}

bool GOutput::scale(Int32 factor) noexcept
{
#if LOUVRE_WL_OUTPUT_VERSION >= 2
    if (version() >= 2)
    {
        wl_output_send_scale(resource(), factor);
        return true;
    }
#endif
    CZ_UNUSED(factor);
    return false;
}

bool GOutput::name(const char *name) noexcept
{
#if LOUVRE_WL_OUTPUT_VERSION >= 4
    if (version() >= 4)
    {
        wl_output_send_name(resource(), name);
        return true;
    }
#endif
    CZ_UNUSED(name);
    return false;
}

bool GOutput::description(const char *description) noexcept
{
#if LOUVRE_WL_OUTPUT_VERSION >= 4
    if (version() >= 4)
    {
        wl_output_send_description(resource(), description);
        return true;
    }
#endif
    CZ_UNUSED(description);
    return false;
}
