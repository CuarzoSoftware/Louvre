#ifndef CZ_RZWPLINUXDMABUFFEEDBACKV1_H
#define CZ_RZWPLINUXDMABUFFEEDBACKV1_H

#include <CZ/Louvre/LResource.h>
#include <CZ/Core/CZWeak.h>

class CZ::Protocols::LinuxDMABuf::RZwpLinuxDmaBufFeedbackV1 final : public LResource
{
public:

    /******************** REQUESTS ********************/

    static void destroy(wl_client *, wl_resource *resource) noexcept;

    /******************** EVENTS ********************/

    // Since 1
    void done() noexcept;
    void formatTable(Int32 fd, UInt32 size) noexcept;
    void mainDevice(wl_array *devices) noexcept;
    void trancheDone() noexcept;
    void trancheTargetDevice(wl_array *devices) noexcept;
    void trancheFormats(wl_array *indices) noexcept;
    void trancheFlags(UInt32 flags) noexcept;

    // The whole feedback: format table, main device, tranches and done
    void send(const LDMAFeedback &feedback) noexcept;

    // The surface of a surface feedback (get_surface_feedback), nullptr for the default one
    LSurface *surface() const noexcept { return m_surface; }

private:
    friend class CZ::Protocols::LinuxDMABuf::GZwpLinuxDmaBufV1;
    RZwpLinuxDmaBufFeedbackV1(GZwpLinuxDmaBufV1 *linuxDMABufRes, UInt32 id, LSurface *surface = nullptr) noexcept;
    ~RZwpLinuxDmaBufFeedbackV1() noexcept = default;
    CZWeak<LSurface> m_surface;
};

#endif // CZ_RZWPLINUXDMABUFFEEDBACKV1_H
