#pragma once
#include "Primitives.h"

namespace arcade::gfx {

inline constexpr float tau = 6.28318530718f;

// Check whole outlines before emitting any segments. A missing decoration is preferable
// to a broken outline that can be mistaken for a safe passage.
inline void Arc(Canvas c, Point centre, float radius, float start, float sweep,
                int segments, float weight, Ink ink)
{
    if (radius <= 0 || sweep == 0 || segments < 1 || !c.Fits(0, segments)) return;
    const auto at = [&](float angle) {
        return Point{centre.x + radius*std::cos(angle), centre.y + radius*std::sin(angle)};
    };
    auto a = at(start);
    for (int i = 1; i <= segments; ++i) {
        const auto b = at(start + sweep*i/segments);
        c.Line(a, b, weight, ink);
        a = b;
    }
}

inline void Ring(Canvas c, Point centre, float radius, float weight, Ink ink, int sides = 16)
{
    if (sides >= 3) Arc(c, centre, radius, 0, tau, sides, weight, ink);
}

template<std::size_t N>
void Polygon(Canvas c, const std::array<Point,N>& vertices, float weight, Ink ink)
{
    static_assert(N >= 3);
    if (!c.Fits(0,N)) return;
    auto prev = vertices.back();
    for (const auto p : vertices) {
        c.Line(prev, p, weight, ink);
        prev = p;
    }
}

inline void Brackets(Canvas c, Point centre, float w, float h, float arm, float weight, Ink ink)
{
    if (!c.Fits(8,0) || w <= 0 || h <= 0 || arm <= 0) return;
    arm = (std::min)({arm, w*.5f, h*.5f});
    for (float dx : {-1.f,1.f}) for (float dy : {-1.f,1.f}) {
        const Point p{centre.x + dx*w*.5f, centre.y + dy*h*.5f};
        c.Rect({p.x-dx*arm*.5f,p.y},arm,weight,ink);
        c.Rect({p.x,p.y-dy*arm*.5f},weight,arm,ink);
    }
}

// No texture changes. Gradients are adjacent horizontal strips of the same hue.
inline void Gradient(Canvas c, Point centre, float w, float h, int strips, Ink top, float bottomAlpha)
{
    if (strips < 2 || !c.Fits(strips,0)) return;
    const float step = h/strips;
    for (int i = 0; i < strips; ++i) {
        const float alpha = top.alpha + (bottomAlpha-top.alpha)*i/(strips-1);
        c.Rect({centre.x,centre.y-h*.5f+(i+.5f)*step}, w, step, {top.rgb,alpha,top.light});
    }
}

} // namespace arcade::gfx
