#pragma once
#include "Animation.h"
#include "Primitives.h"

namespace arcade::gfx {

// Stationary geometry with a pulse travelling down the spokes. Keep the centre free.
inline void CornerWeb(Canvas c, Point corner, float span, float height, unsigned age, Ink ink)
{
    if (!c.Fits(5,21)) return;
    constexpr Point rays[] = {{1,0},{.91f,.22f},{.74f,.52f},{.46f,.78f},{.17f,.94f},{0,1}};
    const auto point = [&](Point ray, float t) {
        return Point{corner.x+span*ray.x*t,corner.y+height*ray.y*t};
    };
    for (int i = 0; i < 6; ++i) {
        c.Line(corner,point(rays[i],1),1.8f,ink);
        if (!i) continue;
        for (float t : {.28f,.54f,.88f})
            c.Line(point(rays[i-1],t),point(rays[i],t),1.6f,ink);
        const float t = float((age+271*i)%2700)/2700.f;
        const float alpha = (std::min)(1.f,ink.alpha*2.2f)*Pulse(age+271*i,2700);
        c.Rect(point(rays[i],t),5,5,{ink.rgb,alpha,.3f});
    }
}

// The grid stays still while one faint scan rolls over it.
inline void ScanGrid(Canvas canvas, Point topLeft, float w, float h, unsigned age, Ink ink)
{
    if (!canvas.Fits(19,0)) return;
    const auto c = canvas.Offset(topLeft);
    for (int i = 1; i < 12; ++i) c.Rect({i*w/12,h*.5f},1.5f,h,ink);
    for (int i = 1; i < 8; ++i) c.Rect({w*.5f,i*h/8},w,1.5f,ink);
    c.Rect({w*.5f,h*(age%3900)/3900.f},w,3,ink);
}

} // namespace arcade::gfx
