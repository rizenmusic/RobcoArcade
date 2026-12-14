#pragma once
#include "Animation.h"
#include "Shapes.h"

namespace arcade::gfx {

// Equal-depth glow layers have the same hue. Put the solid core on a higher depth.
inline void GlowLine(Canvas c, Point from, Point to, float width, Ink ink)
{
    if (!c.Fits(0,2)) return;
    c.Line(from,to,width*2.6f,ink.Fade(.085f));
    c.Line(from,to,width*1.65f,ink.Fade(.18f));
}

inline void Flash(Canvas c, Point centre, float radius, Ink ink)
{
    if (!c.Fits(3,0)) return;
    c.Rect(centre,2*radius,.28f*radius,ink.Fade(.38f));
    c.Rect(centre,.28f*radius,1.65f*radius,ink.Fade(.38f));
    c.Rect(centre,radius,radius,ink.Fade(.2f));
}

// One beam, even for a fast diagonal projectile. Never extend the leading edge.
inline void Trail(Canvas c, Point head, Point velocity, float seconds, float width, Ink ink)
{
    if (seconds <= 0) return;
    c.Line({head.x-velocity.x*seconds,head.y-velocity.y*seconds},head,width,ink);
}

// Stateless, repeatable particles for timed events. Existing arcade::Sparks still handles
// ballistic glyphs. Redrawing a paused frame must never advance gameplay RNG.
inline void Impact(Canvas c, Point centre, float radius, unsigned age, unsigned life, Ink ink)
{
    if (age >= life || !c.Fits(3,10)) return;
    const float u = Progress(age,life), travel = EaseOut(u);
    const Ink fading = ink.Fade(1-u);
    Flash(c,centre,radius*(1-travel),fading);
    Arc(c,centre,radius*(.25f+.75f*travel),tau*.5f,tau*.5f,6,2,fading);
    for (float side : {-1.f,1.f}) for (int i = 0; i < 2; ++i) {
        const Point v{side*radius*(.35f+.58f*i),-radius*(1.25f-.5f*i)};
        const auto pos = [&](float f) { return Point{centre.x+v.x*f,centre.y+v.y*f+u*u*radius*.42f}; };
        c.Line(pos(travel*.73f),pos(travel+.12f),2.5f,fading);
    }
}

} // namespace arcade::gfx
