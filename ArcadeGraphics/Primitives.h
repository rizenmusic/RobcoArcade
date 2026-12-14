#pragma once
#include "../Arcade.h"

// Logical coordinates in, ordinary takeover.xml pieces out. No engine types or global state.
namespace arcade::gfx {

struct Point { float x, y; };

struct Ink {
    unsigned rgb = 0; // zero follows the terminal
    float alpha = 1;
    float light = 0; // -1 black ... 0 ink ... +1 white
    Ink Fade(float factor) const { return {rgb, alpha * std::clamp(factor, 0.f, 1.f), light}; }
};

struct Canvas {
    Painter& painter;
    float sx = 1, sy = 1;
    float depth = 2;
    Point origin{0, 0};

    Canvas At(float z) const { return {painter, sx, sy, z, origin}; }
    Canvas Offset(Point p) const { return {painter, sx, sy, depth, {origin.x+p.x, origin.y+p.y}}; }

    bool Fits(std::size_t boxes, std::size_t beams, std::size_t glyphs = 0) const {
        return boxes <= kBoxes - painter.boxes && beams <= kBeams - painter.beams &&
               glyphs <= kBackGlyphs - painter.back;
    }
    Point Screen(Point p) const { return {(origin.x+p.x)*sx, (origin.y+p.y)*sy}; }

    void Rect(Point pos, float w, float h, Ink ink) const {
        if (!(w > 0 && h > 0 && ink.alpha > 0)) return;
        const auto p = Screen(pos);
        painter.AddBox({true, p.x, p.y, w*sx, h*sy, ink.alpha, ink.light, ink.rgb, 0, depth});
    }
    // A box turned by `angle` (radians, clockwise on screen) about its centre. Uses the box pool.
    void Turned(Point pos, float w, float h, float angle, Ink ink) const {
        if (!(w > 0 && h > 0 && ink.alpha > 0)) return;
        const auto p = Screen(pos);
        painter.AddBox({true, p.x, p.y, w*sx, h*sy, ink.alpha, ink.light, ink.rgb, angle, depth});
    }
    void Line(Point from, Point to, float weight, Ink ink) const {
        if (!(weight > 0 && ink.alpha > 0)) return;
        const auto a = Screen(from), b = Screen(to);
        const float dx = b.x-a.x, dy = b.y-a.y;
        const float length = std::hypot(dx, dy);
        if (length < .5f) return;
        painter.AddBeam({true, (a.x+b.x)*.5f, (a.y+b.y)*.5f, length, weight*sy,
                         std::atan2(dy,dx), ink.alpha, ink.light, ink.rgb, depth});
    }
    // Back glyphs always have depth 1 in XML. A whole run uses a single tile.
    void TextBehind(Point pos, std::string_view run, Ink ink) const {
        if (run.empty() || ink.alpha <= 0 || !Fits(0,0,1)) return;
        const auto p = Screen(pos);
        painter.AddBack({true, p.x, p.y, ink.alpha, ink.light, std::string(run), ink.rgb});
    }
};

} // namespace arcade::gfx
