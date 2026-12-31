#pragma once

#include <CZ/Louvre/Seat/LTouch.h>
#include <unordered_map>

using namespace CZ;

class Touch final : public LTouch
{
public:
    using LTouch::LTouch;

    void touchDownEvent(const CZTouchDownEvent &event) override;
    void touchMoveEvent(const CZTouchMoveEvent &event) override;
    void touchUpEvent(const CZTouchUpEvent &event) override;
    void touchCancelEvent(const CZTouchCancelEvent &event) override;

private:
    float averageY() const;

    // Vertical position of each finger, from 0 (top) to 1 (bottom)
    std::unordered_map<Int32, float> m_fingers;

    // Three-finger swipe
    bool m_swiping { false };
    bool m_swipeDone { false };
    float m_swipeStart { 0.f };
};
