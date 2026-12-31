#pragma once

#include <CZ/Louvre/Seat/LKeyboard.h>
#include <unordered_set>

using namespace CZ;

class Keyboard final : public LKeyboard
{
public:
    using LKeyboard::LKeyboard;

    void keyEvent(const CZKeyboardKeyEvent &event) override;

private:
    // Returns true if the key is one of the compositor's shortcuts
    bool handleShortcut(const CZKeyboardKeyEvent &event);

    // Keys of shortcuts that are still pressed
    std::unordered_set<UInt32> m_shortcutKeys;
};
