#ifndef GOUTPUT_H
#define GOUTPUT_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Ream/WL/RWLSubpixel.h>
#include <CZ/Core/CZTransform.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::Wayland::GOutput final : public LResource
{
public:

    LOutput *output() const noexcept { return m_output; }
    const std::vector<XdgOutput::RXdgOutput*> &xdgOutputRes() const noexcept { return m_xdgOutputRes; }

    /******************** REQUESTS ********************/

#if LOUVRE_WL_OUTPUT_VERSION >= 3
    static void release(wl_client *client, wl_resource *resource) noexcept;
#endif

    /******************** EVENTS ********************/

    // Send all events
    void sendConfiguration() noexcept;

    // Send only the position (wl_output.geometry and xdg_output.logical_position)
    void sendPosition() noexcept;

    // Since 1
    void geometry(Int32 x, Int32 y, Int32 physicalWidth, Int32 physicalHeight, RSubpixel subpixel, const char *make, const char *model, CZTransform transform) noexcept;
    void mode(UInt32 flags, Int32 width, Int32 height, Int32 refresh) noexcept;

    // Since 2
    bool done() noexcept;
    bool scale(Int32 factor) noexcept;

    // Since 4
    bool name(const char *name) noexcept;
    bool description(const char *description) noexcept;

private:
    friend class XdgOutput::RXdgOutput;
    friend class GammaControl::RZwlrGammaControlV1;
    LGLOBAL_INTERFACE
    GOutput(LOutput *output, wl_client *client, Int32 version, UInt32 id) noexcept;
    ~GOutput() noexcept;
    CZWeak<LOutput> m_output;
    std::vector<XdgOutput::RXdgOutput*> m_xdgOutputRes;
    std::vector<GammaControl::RZwlrGammaControlV1*> m_gammaControlRes;
};

#endif // GOUTPUT_H
