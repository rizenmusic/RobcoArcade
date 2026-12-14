#pragma once

#include <algorithm>
#include <cmath>

namespace arcade {

struct Point { float x = 0, y = 0; };
struct Bounds { float left, top, right, bottom; };

inline Point Clamp(Point p, Bounds b)
{
    return {std::clamp(p.x, b.left, b.right), std::clamp(p.y, b.top, b.bottom)};
}

// One target per round. Deltas are distances since the previous poll, never velocities.
// Store the clamped position so the first count back from an edge moves the target.
struct Pointer {
    Point aim;
    Point previous;
    bool baseline = false;
    bool mouse = false;

    void Move(Point delta, float gain, Bounds bounds)
    {
        if (!std::isfinite(delta.x) || !std::isfinite(delta.y) || !std::isfinite(gain) || gain <= 0) return;
        if (delta.x == 0 && delta.y == 0) return;
        aim = Clamp({aim.x + delta.x * gain, aim.y + delta.y * gain}, bounds);
        mouse = true;
    }

    Point ScreenDelta(Point current)
    {
        if (!std::isfinite(current.x) || !std::isfinite(current.y)) {
            baseline = false;
            return {};
        }
        const Point delta = baseline ? Point{current.x - previous.x, current.y - previous.y} : Point{};
        previous = current;
        baseline = true;
        return delta;
    }

    void Screen(Point current, float gain, Bounds bounds)
    {
        Move(ScreenDelta(current), gain, bounds);
    }
};

// Use elapsed milliseconds from a high-resolution clock. The physics step is capped
// at 50 ms too. Freeze deadlines on focus loss and discard the returning input sample.
struct RoundClock {
    unsigned last = 0;
    unsigned now = 0;
    bool active = false;

    bool Advance(unsigned tick, bool focused)
    {
        const unsigned elapsed = tick - last;
        last = tick;
        const bool play = focused && active && elapsed <= 250;
        active = focused;
        if (play) now += (std::min)(elapsed, 50u);
        return play;
    }
};

} // namespace arcade
