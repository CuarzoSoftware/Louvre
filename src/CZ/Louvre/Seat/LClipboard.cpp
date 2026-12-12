#include <CZ/Louvre/Protocols/Wayland/RDataSource.h>
#include <CZ/Louvre/Seat/LClipboard.h>
#include <CZ/Louvre/Seat/LSeat.h>
#include <CZ/Louvre/Seat/LKeyboard.h>
#include <CZ/Louvre/Protocols/Wayland/RDataDevice.h>
#include <CZ/Louvre/Protocols/Wayland/GSeat.h>
#include <CZ/Louvre/Roles/LSurface.h>
#include <CZ/Louvre/LClient.h>
#include <cassert>

using namespace CZ;

LClipboard::LClipboard(const void *params) noexcept : LFactoryObject(FactoryObjectType)
{
    assert(params != nullptr && "Invalid parameter passed to LClipboard constructor.");
    LClipboard**ptr { (LClipboard**) params };
    assert(*ptr == nullptr && *ptr == seat()->clipboard() && "Only a single LClipboard instance can exist.");
    *ptr = this;
}

const std::vector<LClipboard::MimeTypeFile> &LClipboard::mimeTypes() const noexcept
{
    if (m_dataSource)
        return m_dataSource->m_mimeTypes;

    return m_persistentMimeTypes;
}

void LClipboard::clear() noexcept
{
    while (!m_persistentMimeTypes.empty())
    {
        fclose(m_persistentMimeTypes.back().tmp);
        m_persistentMimeTypes.pop_back();
    }
}

bool LClipboard::setContent(const std::vector<std::pair<std::string, std::string>> &content) noexcept
{
    if (m_dataSource)
        m_dataSource->cancelled();

    m_dataSource.reset();
    clear();

    bool ok { true };

    for (const auto &[mimeType, data] : content)
    {
        FILE *tmp { tmpfile() };

        if (!tmp || (!data.empty() && fwrite(data.data(), 1, data.size(), tmp) != data.size()))
        {
            if (tmp)
                fclose(tmp);

            ok = false;
            break;
        }

        fflush(tmp);
        m_persistentMimeTypes.push_back({ mimeType, tmp });
    }

    if (!ok)
        clear();

    // The focused client gets it now (others when focused, see LKeyboard::setFocus())
    if (seat()->keyboard()->focus())
    {
        for (auto *gSeat : seat()->keyboard()->focus()->client()->seatGlobals())
        {
            if (gSeat->dataDeviceRes())
            {
                gSeat->dataDeviceRes()->createOffer(Protocols::Wayland::RDataSource::Clipboard);
                break;
            }
        }
    }

    return ok;
}
