#pragma once

#include "ArcadeInput.h"

namespace arcade {

// Both free-cursor games share the terminal surface. Menus keep their own
// 665 x 476 coordinate system, including when opened from fullscreen play.
struct Layout {
    float sx, sy, x = 0, y = 0;
    Point Screen(Point p) const { return {x + p.x * sx, y + p.y * sy}; }
    Point Local(Point p) const { return {(p.x - x) / sx, (p.y - y) / sy}; }
};

constexpr float terminalWidth = 920.f, terminalHeight = 630.f;
inline Layout Terminal(float width, float height)
{
    const float scale = (std::min)(width / terminalWidth, height / terminalHeight);
    return {scale, scale, (width - terminalWidth * scale) / 2, (height - terminalHeight * scale) / 2};
}

struct Button {
    float x, y, w, h;
    bool Contains(Point p) const { return std::abs(p.x-x) <= w/2 && std::abs(p.y-y) <= h/2; }
};
constexpr Button pauseHint{805, 23, 198, 42};
constexpr Button CardButton(int i, bool full)
{
    return full ? Button{460.f + (i-1)*300, 579, 276, 74}
                : Button{332.f + (i-1)*215, 431, 198, 60};
}

} // namespace arcade
