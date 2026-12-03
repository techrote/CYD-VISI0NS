#pragma once

#include <cstdint>

namespace vl {

enum class RichTouchAction : uint8_t { None, Previous, Next, ToggleAutochange };

// Gesture recognition for the three horizontal thirds of the native display.
// A short, still touch in the outside thirds selects adjacent scenes. Holding
// the middle third toggles the automatic gallery once after 650 ms.
class RichTouchGesture {
public:
    RichTouchAction update(bool pressed, int16_t x, int16_t y, uint32_t now_ms) {
        if (pressed) {
            if (!down_) {
                down_ = true;
                moved_ = false;
                long_fired_ = false;
                press_x_ = x;
                press_y_ = y;
                press_ms_ = now_ms;
            } else if (!moved_) {
                const int dx = static_cast<int>(x) - press_x_;
                const int dy = static_cast<int>(y) - press_y_;
                if (dx * dx + dy * dy > kMoveThresholdSquared) moved_ = true;
            }
            if (!moved_ && !long_fired_ && inMiddle(press_x_) &&
                static_cast<uint32_t>(now_ms - press_ms_) >= kLongPressMs) {
                long_fired_ = true;
                return RichTouchAction::ToggleAutochange;
            }
            return RichTouchAction::None;
        }

        if (!down_) return RichTouchAction::None;
        const uint32_t held_ms = static_cast<uint32_t>(now_ms - press_ms_);
        down_ = false;
        if (moved_ || long_fired_ || held_ms > kLongPressMs) return RichTouchAction::None;
        if (press_x_ < kScreenWidth / 3) return RichTouchAction::Previous;
        if (press_x_ >= (2 * kScreenWidth) / 3) return RichTouchAction::Next;
        return RichTouchAction::None;
    }

    void reset() { down_ = moved_ = long_fired_ = false; }

private:
    static constexpr int kScreenWidth = 320;
    static constexpr int kMoveThresholdSquared = 256;
    static constexpr uint32_t kLongPressMs = 650;

    static bool inMiddle(int16_t x) {
        return x >= kScreenWidth / 3 && x < (2 * kScreenWidth) / 3;
    }

    bool down_ = false;
    bool moved_ = false;
    bool long_fired_ = false;
    int16_t press_x_ = 0;
    int16_t press_y_ = 0;
    uint32_t press_ms_ = 0;
};

}  // namespace vl
