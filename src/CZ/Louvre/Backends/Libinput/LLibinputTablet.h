#ifndef LLIBINPUTTABLET_H
#define LLIBINPUTTABLET_H

#include <CZ/Louvre/Louvre.h>
#include <libinput.h>
#include <memory>
#include <unordered_map>
#include <vector>

/// @cond INTERNAL
/// Turns the tablet events of libinput into CZEvents
class CZ::LLibinputTablet
{
public:
    LLibinputTablet() noexcept = default;
    ~LLibinputTablet() noexcept { clear(); }
    CZ_DISABLE_COPY(LLibinputTablet)

    /// The controls of a pad, nullptr if the device isn't one.
    static std::shared_ptr<const CZTabletPadInfo> PadInfo(libinput_device *dev) noexcept;

    /// Sends the event to target. Returns false if it's not a tablet event.
    bool dispatch(libinput_event *ev, const std::shared_ptr<CZInputDevice> &device, CZObject &target) noexcept;

    /// Forgets the tools without a serial number used on it.
    void deviceRemoved(const CZInputDevice *device) noexcept;

    /// Forgets every tool. Before the libinput context is destroyed.
    void clear() noexcept;

private:
    struct Tool
    {
        std::shared_ptr<CZTabletTool> tool;
        const CZInputDevice *device; // nullptr if it's unique: it can be used on others
    };

    const std::shared_ptr<CZTabletTool> &getTool(libinput_tablet_tool *native, const CZInputDevice *device) noexcept;
    void forget(libinput_tablet_tool *native, Tool &tool) noexcept;
    void dispatchTool(libinput_event *ev, const std::shared_ptr<CZInputDevice> &device, CZObject &target) noexcept;
    void dispatchPad(libinput_event *ev, const std::shared_ptr<CZInputDevice> &device, CZObject &target) noexcept;

    // libinput gives the same handle to a tool each time it's used, while referenced
    std::unordered_map<libinput_tablet_tool*, Tool> m_tools;

    // The mode of each group of a pad
    std::unordered_map<const CZInputDevice*, std::vector<UInt32>> m_padModes;
};
/// @endcond

#endif // LLIBINPUTTABLET_H
