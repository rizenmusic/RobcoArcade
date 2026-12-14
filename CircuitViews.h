#pragma once
#include "Helios.h"
#include "Bankshot.h"
#include <utility>

namespace circuitview {
// 0 = native terminal phosphor ink (matches Lucky 21, Decrypt, Pong, Horde).
constexpr unsigned ink = 0;
constexpr unsigned amber = 0xFFC961;
constexpr unsigned crimson = 0xFF7A6E;
constexpr float pi = 3.14159265f;
using arcade::Point;

struct Canvas {
    arcade::Painter pen;
    arcade::Layout layout;
    float width, height;
    Canvas(arcade::Frame& f, float w, float h) : pen{f}, layout{w / 665.f, h / 476.f}, width(w), height(h) {}

    void Box(float x, float y, float w, float h, unsigned color, float alpha = 1.f, float angle = 0.f,
             float white = 0.f, float depth = 3.f) {
        pen.AddBox({true, layout.x + x * layout.sx, layout.y + y * layout.sy, w * layout.sx, h * layout.sy, alpha, white, color, angle, depth});
    }
    void Beam(float x, float y, float length, float thick, float angle, unsigned color, float alpha = 1.f,
              float white = 0.f, float depth = 2.f) {
        pen.AddBeam({true, layout.x + x * layout.sx, layout.y + y * layout.sy, length * layout.sx, thick * layout.sy, angle, alpha, white, color, depth});
    }
    void Line(Point a, Point b, float thick, unsigned color, float alpha = 1.f, float white = 0.f, float depth = 2.f) {
        const float x = (b.x - a.x) * layout.sx, y = (b.y - a.y) * layout.sy;
        const float len = std::hypot(x, y);
        if (len < 0.5f) return;
        pen.AddBeam({true, layout.x + (a.x + b.x) * layout.sx * .5f, layout.y + (a.y + b.y) * layout.sy * .5f,
                      len, thick * layout.sy, std::atan2(y, x), alpha,
                     white, color, depth});
    }
    // A box from one point to another on the box layer (over the beams).
    void LineBox(Point a, Point b, float thick, unsigned color, float alpha = 1.f, float white = 0.f, float depth = 3.f) {
        const float x = (b.x - a.x) * layout.sx, y = (b.y - a.y) * layout.sy;
        const float len = std::hypot(x, y);
        if (len < 0.5f) return;
        pen.AddBox({true, layout.x + (a.x + b.x) * layout.sx * .5f, layout.y + (a.y + b.y) * layout.sy * .5f,
                      len, thick * layout.sy, alpha, white, color,
                    std::atan2(y, x), depth});
    }
    void Text(float x, float y, std::string text, unsigned color = ink, float alpha = 1.f, float white = 0.f,
              int font = 5, float maxWidth = 0) {
        pen.AddFront({true, layout.x + x * layout.sx, layout.y + y * layout.sy, alpha, white, std::move(text), color, font,
                      {maxWidth * layout.sx, 28.f * layout.sy}});
    }
    // Hollow diamond drawn from four perimeter edges.
    void DiamondFrame(float x, float y, float radius, float thick, unsigned color, float alpha = 1.f,
                      float rot = 0.f, float white = 0.f, float depth = 3.f) {
        const float side = radius * 1.41421356f + thick * .5f;
        const float mid = radius * 0.70710678f;
        for (int j = 0; j < 4; ++j) {
            const float a = rot + pi * .25f + j * pi * .5f;
            Box(x + std::cos(a) * mid, y + std::sin(a) * mid, side, thick, color, alpha, a + pi * .5f, white, depth);
        }
    }
    // Hollow rectangle drawn from four perimeter edges.
    void RectFrame(float x, float y, float w, float h, float thick, unsigned color, float alpha = 1.f,
                   float white = 0.f) {
        Box(x, y - h * .5f, w + thick, thick, color, alpha, 0.f, white);
        Box(x, y + h * .5f, w + thick, thick, color, alpha, 0.f, white);
        Box(x - w * .5f, y, thick, h, color, alpha, 0.f, white);
        Box(x + w * .5f, y, thick, h, color, alpha, 0.f, white);
    }
    void Corners(float x, float y, float r, float len, unsigned color, float alpha = 1.f, float white = 0.f,
                 float depth = 3.f) {
        for (float a : {-1.f, 1.f})
            for (float b : {-1.f, 1.f}) {
                Box(x + a * (r - len * .5f), y + b * r, len, 2.2f, color, alpha, 0.f, white, depth);
                Box(x + a * r, y + b * (r - len * .5f), 2.2f, len, color, alpha, 0.f, white, depth);
            }
    }
    // A short run of the compact font behind everything (back glyphs keep their slot and text);
    // with a width it shrinks to fit, never grows.
    void Behind(float x, float y, std::string text, unsigned color = ink, float alpha = 1.f, float white = 0.f,
                float maxWidth = 0) {
        pen.AddBack({true, layout.x + x * layout.sx, layout.y + y * layout.sy, alpha, white, std::move(text), color, 3,
                     {maxWidth * layout.sx, maxWidth > 0 ? 28.f * layout.sy : 0.f}});
    }
    // Sparks go after any back glyphs already placed (from), so those keep their slots.
    template <class Game> void Effects(const Game& g, unsigned sparkColor = ink) {
        const std::size_t from = pen.back;
        arcade::DrawSparks(g.sparks, g.now, pen);
        for (std::size_t i = from; i < pen.back; ++i)
            if (auto& spark = pen.frame.back[i]; spark.on) {
                spark.x = layout.x + spark.x * layout.sx;
                spark.y = layout.y + spark.y * layout.sy;
                spark.rgb = spark.white > 0.35f ? amber : sparkColor;
            }
        g.feedback.shake.Draw(pen.frame, g.now, width, height);
    }
    void Result(int winner, unsigned age, std::string_view win, std::string_view loss, unsigned color) {
        if (winner == 1)
            arcade::DrawConnectTransition(pen, width, height, age, win, color);
        else {
            const float fade = 1.f - arcade::Fade(age, 280);
            Box(332.5f, 238, 420, 3, crimson, 1.f - fade);
            for (float sign : {-1.f, 1.f})
                Box(332.5f, 238 + sign * 52 * fade, 410, 2, crimson, .85f);
            pen.AddLabel({true, 332.5f * layout.sx, 238 * layout.sy, fade, std::string(loss)});
        }
    }
};
} // namespace circuitview

namespace helios {
// FNV quicksorts UI geometry by depth, swapping even equal keys. Keep overlapping inks
// apart, between the spark glyphs (1) and the front text (5). Neighbours share half a
// pixel at each joint, so alternate their depths even when only one cell is flashing.
// The bore alternates by two steps (2.125 / 2.375) to stay off the housing.
namespace z {
constexpr float grid = 1.25f, via = 1.375f, highlight = 1.5f, pipe = 1.75f, alternate = .125f;
constexpr float connector = 2.f, bore = 2.125f, housing = 2.25f, markings = 2.5f, glow = 2.75f;
constexpr float core = 3.125f, stubCore = 3.375f, flange = 3.5f, symbol = 3.75f;
constexpr float effect = 4.f, tip = 4.25f, brackets = 4.5f, veil = 4.625f, pointer = 4.75f, bars = 4.875f;
}

inline arcade::Frame View(const Game& g, float width, float height, std::string_view win, std::string_view loss,
                          bool showPointer = true, bool full = false, std::string_view pause = "[P] PAUSE",
                          std::string_view repair = {}) {
    using namespace circuitview;
    arcade::Frame frame;
    Canvas v(frame, width, height);
    const auto board = BoardLayout(width, height, full);
    v.layout = board;

    // A win first sends one rush of current from IN to OUT; a loss browns the board out.
    constexpr unsigned kRushMs = 350, kBrownoutMs = 450;
    const unsigned age = g.winner ? g.now - g.since : 0u;
    const bool result = (g.winner == 2 && age >= kBrownoutMs) || (g.winner == 1 && age >= kRushMs);
    const float iy = g.Centre(g.inlet).y, oy = g.Centre(g.outlet).y;
    // The bonuses the player brought in sit quietly left of the board, in the half away from
    // IN: a dim heading, a hairline and one row each (room for four, each shrunk to the
    // column between the screen edge and the frame). Fixed text takes the
    // first back slots, so the sparks after it never move it.
    std::array<std::string, 4> bonuses{};
    std::size_t bonusCount = 0;
    if (g.fixedCount)
        bonuses[bonusCount++] = repair.empty() ? "FIXED " + std::to_string(g.fixedCount) : std::string(repair);
    if (!result && bonusCount) {
        constexpr float listX = left - 72.f, rowH = 15.f;
        const float listH = 18.f + rowH * float(bonusCount);
        const float listY = iy >= top + size * .5f ? top + 10.f : top + size - 10.f - listH;
        v.Behind(listX, listY, "BONUS", ink, .34f);
        v.Beam(listX, listY + 9.f, 92.f, 1.f, 0.f, ink, .18f, 0.f, z::grid);
        for (std::size_t k = 0; k < bonusCount; ++k)
            v.Behind(listX, listY + 18.f + rowH * (float(k) + .5f), bonuses[k], ink, .55f, 0.f, 120.f);
    }
    v.Effects(g, ink);
    if (result) {
        v.layout = {width / 665.f, height / 476.f};
        v.Result(g.winner, age - (g.winner == 1 ? kRushMs : kBrownoutMs), win, loss, ink);
        return frame;
    }

    const float pulse = .5f + .5f * std::sin(g.now * .008f);
    const unsigned ms = g.RemainingMs();
    const bool critical = g.running && ms <= 8000u;
    const unsigned heatColor = g.shorted || critical ? crimson : (g.running && ms <= 15000u) ? amber : ink;
    const float brownout = g.winner == 2 ? std::clamp(age / float(kBrownoutMs), 0.f, 1.f) : 0.f;
    const float lights = 1.f - .7f * brownout;

    // The rail and labels share the top row with the clickable pause hint.
    if (full) v.layout = arcade::Terminal(width, height);
    const float hudY = full ? arcade::pauseHint.y : 20.f;
    const float mid = full ? 460.f : 332.5f;
    v.Beam(mid, full ? 44.f : 38.f, full ? 888.f : 628.f, 1.5f, 0.f, ink, .26f);
    if (g.winner == 1) {
        v.Text(mid, hudY, "LINK ESTABLISHED", ink, 1.f, .45f);
    } else {
        if (full) {
            v.Text(138, hudY, "HELIOS CIRCUIT", ink, lights, .35f);
            v.Text(arcade::pauseHint.x, hudY, std::string(pause), ink, .84f * lights, 0.f, 3);
        }
        const bool arming = !g.running && g.grace > 0;
        const float heatBlink = (critical && ((g.now / 180u) % 2 == 0)) ? .45f : 1.f;
        v.Text(full ? 326.f : 86.f, hudY, g.shorted ? "SHORT!" : arming ? "ARMING" : "HEAT", heatColor, heatBlink * lights);
        const unsigned countdown = arming ? g.grace - (std::min)(g.grace, g.now - g.startedAt) : ms;
        v.Text(full ? 644.f : 580.f, hudY, std::to_string((countdown + 999u) / 1000u) + " S",
               arming ? amber : heatColor, (arming ? .9f : heatBlink) * lights);
        // The heat gauge: a row of cells filling left to right, marks where it turns amber and red.
        const float barLeft = full ? 390.f : left, barW = full ? 204.f : size;
        const float barX = barLeft + barW * .5f;
        v.Beam(barX, hudY - 6.f, barW + 4.f, 1.2f, 0.f, ink, .30f);
        v.Beam(barX, hudY + 6.f, barW + 4.f, 1.2f, 0.f, ink, .30f);
        const float fill = g.limit ? std::clamp(g.heatMs / float(g.limit), 0.f, 1.f) : 0.f;
        constexpr int kCells = 18;
        const float cellW = barW / kCells;
        for (int k = 0; k < kCells; ++k) {
            const float lit = std::clamp(fill * kCells - k, 0.f, 1.f);
            v.Box(barLeft + (k + .5f) * cellW, hudY, cellW - 2.f, 7.f, heatColor, .16f + .76f * lit, 0.f,
                  lit >= 1.f && g.shorted ? .45f * pulse : lit > 0.f ? .12f : 0.f);
        }
        for (unsigned at : {15000u, 8000u})
            if (g.limit > at)
                v.Box(barLeft + barW * (1.f - float(at) / float(g.limit)), hudY - 9.5f, 2.f, 5.f,
                      at == 8000u ? crimson : amber, .75f);
    }
    v.layout = board;

    // The board: frame, a faint outer line with corner brackets, fine gridlines with vias where
    // they cross, and one slow scan rolling down under the pipes.
    const float pitch = g.Pitch();
    const float cx = left + size * .5f, cy = top + size * .5f;
    for (float s : {0.f, size}) {
        v.Beam(cx, top + s, size + 2.f, 2.f, 0.f, ink, .54f, 0.f, z::grid);
        v.Beam(left + s, cy, size + 2.f, 2.f, pi * .5f, ink, .54f, 0.f, z::grid);
    }
    for (float s : {-7.f, size + 7.f}) {
        v.Beam(cx, top + s, size + 15.f, 1.f, 0.f, ink, .16f, 0.f, z::grid);
        v.Beam(left + s, cy, size + 15.f, 1.f, pi * .5f, ink, .16f, 0.f, z::grid);
    }
    v.Corners(cx, cy, size * .5f + 7.f, 24.f, ink, .80f, .20f, z::via);
    for (int k = 1; k < g.n; ++k) {
        v.Beam(cx, top + k * pitch, size, 1.f, 0.f, ink, .14f, 0.f, z::grid);
        v.Beam(left + k * pitch, cy, size, 1.f, pi * .5f, ink, .14f, 0.f, z::grid);
    }
    for (int a = 1; a < g.n; ++a)
        for (int b = 1; b < g.n; ++b)
            v.Beam(left + a * pitch, top + b * pitch, 4.5f, 4.5f, pi * .25f, ink, 1.f, -.50f, z::via);
    if (!g.winner) {
        const float scan = top + 6.f + (size - 12.f) * float(g.now % 5200u) / 5200.f;
        v.Beam(cx, scan, size, 3.f, 0.f, ink, .05f, 0.f, z::grid);
        v.Beam(cx, scan, size, 12.f, 0.f, ink, .022f, 0.f, z::grid);
    }

    // Current runs into newly connected cells one after another, from the click outward; the whole
    // run takes at most ~0.3 s. A win shows its own rush instead.
    std::array<float, std::tuple_size_v<decltype(g.board)>> fill{}, flash{};
    for (int i = 0; i < g.n * g.n; ++i) {
        const auto& c = g.board[i];
        if (!c.live) continue;
        unsigned first = c.depth, count = 0;
        for (int j = 0; j < g.n * g.n; ++j)
            if (g.board[j].live && g.board[j].litAt == c.litAt) {
                first = (std::min)(first, g.board[j].depth);
                ++count;
            }
        const unsigned delay = g.winner || c.hazard ? 0u : (c.depth - first) * (std::min)(40u, 260u / count);
        const unsigned since = g.now - c.litAt;
        fill[i] = g.winner || c.hazard ? 1.f : since < delay ? 0.f : (std::min)(1.f, float(since - delay) / 60.f);
        flash[i] = since < delay ? 0.f : arcade::Fade(since - delay, 260u);
    }
    // The win's rush: a head of current from IN (-1) through every live cell (by depth) to OUT.
    const bool rushing = g.winner == 1;
    const float rush = rushing ? -1.f + float(g.powered + 2) * (std::min)(1.f, age / 300.f) : -9.f;

    struct Spot { Point at; float size, white; };
    std::array<Spot, 96> spots;
    int spotCount = 0;
    const auto spot = [&](Point p, float s, float white) {
        if (spotCount < int(spots.size())) spots[spotCount++] = {p, s, white};
    };
    // A charge running along a path: a bright head and two fading squares behind it. The gaps keep
    // the squares apart on a 45-degree run and across a bend, so equal depths never overlap.
    const auto charge = [&](auto&& along, float d, float head, float white) {
        spot(along(d), head, white);
        if (d >= head * 1.45f) spot(along(d - head * 1.45f), head * .68f, white * .74f);
        if (d >= head * 2.45f) spot(along(d - head * 2.45f), head * .46f, white * .48f);
    };

    // Board cells. Pipes are opaque shades of the ink (white < 0), so pieces that overlap at a bend
    // never pile up brighter and nothing under them shows through. A cold pipe is a dim pipe with a
    // dark bore; current fills the bore with a bright core. Bends are cut at 45 degrees, like a
    // trace on a circuit board.
    constexpr float coldShade = -.62f, liveShade = -.30f, darkShade = -.84f;
    const float half = pitch * .5f;
    const float chamfer = pitch * .22f;
    for (int i = 0; i < g.n * g.n; ++i) {
        const auto& c = g.board[i];
        const Point p = g.Centre(i);
        const float x = p.x, y = p.y;
        const float offset = ((i / g.n + i % g.n) & 1) ? z::alternate : 0.f;

        // Burnt socket: a dark dead plate with a dim cross, quieter than anything that matters.
        if (!c.mask) {
            v.Beam(x, y, pitch - 12.f, pitch - 12.f, 0.f, ink, 1.f, -.88f, z::housing);
            for (float a : {-.7854f, .7854f})
                v.Beam(x, y, pitch * .40f, 2.4f, a, ink, 1.f, -.58f, z::markings);
            continue;
        }

        // Overload hazard: a transformer housing with hazard stripes and a red "!", leads to all
        // four sides. Everything but the "!" is the display's own ink; when current reaches it, arcs
        // jump between the leads and the housing flashes.
        if (c.hazard) {
            const bool hot = c.live;
            const float hs = pitch * .28f;
            const float hPulse = .5f + .5f * std::sin(g.now * (hot ? .030f : .006f) + i);
            const float leadShade = hot ? -.12f : -.50f;
            v.Beam(x, y, pitch + 1.f, 5.f, 0.f, ink, 1.f, leadShade, z::pipe + offset);
            v.Beam(x, y, pitch + 1.f, 5.f, pi * .5f, ink, 1.f, leadShade, z::pipe + offset);
            v.Beam(x, y, hs * 2.f, hs * 2.f, 0.f, ink, 1.f, darkShade, z::housing);
            // Diagonal stripes clipped to the housing: each stripe's chord across the square.
            const float s = hs * .62f, stripe = hs * .30f;
            for (float k : {-1.5f, -.5f, .5f, 1.5f}) {
                const float o = k * s;
                const float chord = 2.f * (hs * 1.41421356f - std::abs(o)) - stripe;
                if (chord <= 1.f) continue;
                v.Beam(x + o * .70710678f, y + o * .70710678f, chord, stripe, -pi * .25f, amber,
                       hot ? .70f + .30f * hPulse : .46f + .10f * hPulse, hot ? .35f * hPulse : 0.f, z::markings);
            }
            v.RectFrame(x, y, hs * 2.f, hs * 2.f, 2.6f, ink, 1.f, hot ? .25f + .65f * hPulse : -.22f);
            v.Box(x, y + .5f, 11.f, 17.f, ink, 1.f, 0.f, darkShade);
            v.Box(x, y - 2.5f, 3.2f, 8.f, crimson, 1.f, 0.f, hot ? .35f * hPulse : 0.f, z::symbol);
            v.Box(x, y + 5.f, 3.2f, 3.2f, crimson, 1.f, 0.f, hot ? .35f * hPulse : 0.f, z::symbol);
            if (hot) {
                // An arc from one lead to the opposite one, redrawn every 70 ms.
                const unsigned seed = (g.now / 70u) * 2654435761u + unsigned(i) * 40503u;
                const bool across = (seed >> 7) & 1u;
                Point prev{-(hs + 5.f), 0.f};
                for (int k = 1; k <= 4; ++k) {
                    const float jitter = float((seed >> (k * 5)) % 23u) / 11.f - 1.f;
                    Point next{-(hs + 5.f) + k * (hs + 5.f) * .5f, k == 4 ? 0.f : jitter * hs * .62f};
                    const Point a = across ? Point{prev.y, prev.x} : prev, b = across ? Point{next.y, next.x} : next;
                    v.LineBox({x + a.x, y + a.y}, {x + b.x, y + b.y}, 2.f, ink, .95f, .80f, z::effect);
                    prev = next;
                }
            }
            continue;
        }

        // A quick 90-degree turn on click that overshoots a little and settles.
        float rotOffset = 0.f;
        if (i == g.turned && g.now - g.turnAt < 150u) {
            const float t = float(g.now - g.turnAt) / 150.f, u = t - 1.f;
            const float eased = 1.f + 2.2f * u * u * u + 1.2f * u * u;
            rotOffset = -pi * .5f * (1.f - eased);
        }
        const float cs = std::cos(rotOffset), sn = std::sin(rotOffset);
        auto at = [&](float lx, float ly) { return Point{x + lx * cs - ly * sn, y + lx * sn + ly * cs}; };

        const bool hot = c.live && fill[i] > 0.f;
        const float litFlash = hot ? flash[i] : 0.f;
        const unsigned bodyColor = c.fixed ? amber : ink;
        const float bodyShade = hot ? liveShade : c.fixed ? -.36f : coldShade;
        const float bodyThick = hot ? 10.f : 9.f;
        float coreWhite = .25f + .55f * litFlash;
        if (rushing && c.live && rush >= float(c.depth))
            coreWhite = .5f + .42f * std::clamp(1.f - (rush - float(c.depth) - 1.f) / 3.f, 0.f, 1.f);
        constexpr float coreThick = 3.6f, boreThick = 3.4f;

        // The two contacts: the one current came in by first, so the polyline runs entry to exit.
        int da = -1, db = -1;
        for (int d = 0; d < 4; ++d)
            if (c.mask & (1u << d)) (da < 0 ? da : db) = d;
        if (c.live && c.entry == db) std::swap(da, db);

        // The pipe's centre line in the cell, edge to edge.
        std::array<Point, 4> line{};
        int points = 0;
        const bool straight = (da ^ db) == 2;
        if (c.cap) {
            // Arms stop at the capacitor's housing.
            line = {Point{dx[da] * half, dy[da] * half}, Point{dx[da] * 15.f, dy[da] * 15.f},
                    Point{dx[db] * 15.f, dy[db] * 15.f}, Point{dx[db] * half, dy[db] * half}};
            points = 4;
        } else if (straight) {
            line[0] = {dx[da] * half, dy[da] * half};
            line[1] = {dx[db] * half, dy[db] * half};
            points = 2;
        } else {
            line = {Point{dx[da] * half, dy[da] * half}, Point{dx[da] * chamfer, dy[da] * chamfer},
                    Point{dx[db] * chamfer, dy[db] * chamfer}, Point{dx[db] * half, dy[db] * half}};
            points = 4;
        }
        std::array<float, 3> segment{};
        float total = 0.f;
        for (int k = 0; k + 1 < points; ++k)
            total += segment[k] = std::hypot(line[k + 1].x - line[k].x, line[k + 1].y - line[k].y);
        // The point `dist` along the centre line, turned with the cell.
        const auto along = [&](float dist) {
            for (int k = 0; k + 1 < points; ++k) {
                if (dist <= segment[k] || k + 2 == points) {
                    const float f = segment[k] > 0.f ? (std::min)(dist / segment[k], 1.f) : 0.f;
                    return at(line[k].x + (line[k + 1].x - line[k].x) * f, line[k].y + (line[k + 1].y - line[k].y) * f);
                }
                dist -= segment[k];
            }
            return at(0.f, 0.f);
        };
        // Draw the first `limit` of it: every piece runs a little past a joint so the outer edges meet
        // in a clean mitre (tan 22.5 deg of half the width), and half a pixel past the cell's edge so
        // cells join. A cut end stops exactly where the current has got to.
        auto run = [&](float thick, bool box, unsigned color, float white, float depth, float limit) {
            const float mitre = thick * .5f * .41421356f;
            float walked = 0.f;
            for (int k = 0; k + 1 < points; ++k) {
                const float len = segment[k], start = walked;
                walked += len;
                if (start >= limit) break;
                if (c.cap && k == 1) continue; // The housing covers the middle.
                if (len < .5f) continue;
                const float use = (std::min)(len, limit - start);
                const bool cut = use < len;
                Point a = line[k];
                const Point u{(line[k + 1].x - a.x) / len, (line[k + 1].y - a.y) / len};
                Point b{a.x + u.x * use, a.y + u.y * use};
                const float headA = k == 0 ? .5f : c.cap ? 0.f : mitre;
                const float headB = cut ? 0.f : k + 2 == points ? .5f : c.cap ? 0.f : mitre;
                a = {a.x - u.x * headA, a.y - u.y * headA};
                b = {b.x + u.x * headB, b.y + u.y * headB};
                const Point pa = at(a.x, a.y), pb = at(b.x, b.y);
                if (box)
                    v.LineBox(pa, pb, thick, color, 1.f, white, depth);
                else
                    v.Line(pa, pb, thick, color, 1.f, white, depth);
            }
        };
        run(bodyThick, false, bodyColor, bodyShade, z::pipe + offset, total);
        if (!hot || fill[i] < 1.f)
            run(boreThick, true, bodyColor, c.fixed ? -.74f : -.86f, z::bore + 2.f * offset, total);
        if (hot) {
            run(coreThick, true, ink, coreWhite, z::core + offset, total * fill[i]);
            // A coupling flange where the current leaves the cell; the next cell shares it. The inlet
            // also gets one where it meets the IN pipe.
            for (int k = 0; k < 2; ++k) {
                const int d = k ? db : da;
                if (!k && i != g.inlet) continue;
                if (k && (fill[i] < 1.f || (i == g.tipCell && d == g.tipDir) || (i == g.outlet && d == 1))) continue;
                const Point f = at(dx[d] * half, dy[d] * half);
                v.Box(f.x, f.y, (d % 2) ? 4.f : 16.f, (d % 2) ? 16.f : 4.f, ink, 1.f, rotOffset,
                      .15f + .40f * litFlash, z::flange + offset);
            }
        }

        // Centre hub: capacitor (diamond frame + plates) or the repair lock's rivets.
        if (c.cap) {
            const bool charged = c.live && fill[i] >= .5f;
            const unsigned capColor = charged ? ink : amber;
            // Once OUT is connected, point to the bypassed capacitors instead of the outlet.
            const float emphasis = g.missingCap && !c.live ? pulse : 0.f;
            v.Beam(x, y, 26.f, 26.f, pi * .25f + rotOffset, ink, 1.f, darkShade, z::housing);
            v.DiamondFrame(x, y, 16.f + 4.f * emphasis, 2.6f + 1.4f * emphasis, capColor, 1.f,
                           rotOffset, charged ? .35f + .35f * litFlash : 0.f, z::flange);
            for (float s : {-4.2f, 4.2f})
                v.Box(x + s, y, 2.8f, 11.5f, capColor, 1.f, 0.f, charged ? .65f : .20f);
        } else if (c.fixed) {
            const float rv = pitch * .36f;
            for (float r : {-rv, rv})
                v.Box(x + r, y + r, 3.5f, 3.5f, amber, .80f);
        }

        if (rushing && c.live) {
            const float d = rush - float(c.depth);
            if (d >= 0.f && d < 1.f) charge(along, d * total, 9.f, .95f);
        } else if (hot && fill[i] >= 1.f && !c.cap && !g.winner) {
            // A charge pulse running along the core, one every 3 live cells: one 480 ms cycle,
            // exactly 160 ms per cell. A 9000 ms reset used to skip 1/4 cycle.
            const unsigned phase = (g.now % 480u + 480u - c.depth % 3u * 160u) % 480u;
            if (phase < 160u) charge(along, phase / 160.f * total, 6.5f, .95f);
        }
    }

    // Where the live trace stops: a flickering amber spark at the open end.
    if (!g.winner && !g.shorted && !g.missingCap && g.tipCell >= 0 && g.tipDir >= 0 && fill[g.tipCell] >= 1.f) {
        const Point tp = g.Centre(g.tipCell);
        const float tx = tp.x + dx[g.tipDir] * pitch * .48f;
        const float ty = tp.y + dy[g.tipDir] * pitch * .48f;
        const float flick = .5f + .5f * std::sin(g.now * .045f);
        const float spin = float((g.now / 60u) % 4u) * pi * .125f;
        v.Beam(tx, ty, 14.f + 4.f * flick, 14.f + 4.f * flick, spin, amber, .30f + .20f * flick, .30f, z::glow);
        for (float a : {0.f, pi * .5f})
            v.Box(tx, ty, 11.f + 4.f * flick, 2.4f, amber, 1.f, spin + a, .55f + .35f * flick, z::tip);
    }

    // Keep the moving highlight out of the cell loop so hovering doesn't reassign pipe tiles. The
    // brackets snap in a little when the cell turns.
    if (g.selected >= 0 && !g.winner) {
        const auto p = g.Centre(g.selected);
        const auto& c = g.board[g.selected];
        if (c.mask && !c.hazard)
            v.Beam(p.x, p.y, pitch - 5.f, pitch - 5.f, 0.f, c.cap ? amber : ink, .12f, 0.f, z::highlight);
        const float click = g.selected == g.turned ? arcade::Fade(g.now - g.turnAt, 200u) : 0.f;
        v.Corners(p.x, p.y, pitch * .5f - 3.f - 3.f * click, 13.f, ink, .95f, .55f + .40f * click, z::brackets);
    }

    // IN / OUT: pipe stubs with a connector block at the far end and a flange at the board.
    const bool online = g.winner == 1;
    const bool arrived = online && rush >= float(g.powered);
    const unsigned outColor = online ? ink : amber;
    v.Text(48.f, iy, "IN", ink, lights, .35f);
    v.Text(612.f, oy, "OUT", outColor, lights, online ? .45f : 0.f);
    v.Line({left - 62.f, iy}, {left + .5f, iy}, 10.f, ink, 1.f, liveShade, z::connector);
    v.Box(left - 31.f, iy, 62.f, 3.6f, ink, 1.f, 0.f, rushing ? .75f : .25f + .20f * pulse, z::stubCore);
    v.Box(left - 62.f, iy, 8.f, 22.f, ink, 1.f, 0.f, .20f, z::flange);
    v.Line({left + size - .5f, oy}, {left + size + 52.f, oy}, online ? 10.f : 9.f, outColor, 1.f,
           online ? liveShade : -.36f, z::connector);
    if (online) v.Box(left + size + 26.f, oy, 52.f, 3.6f, ink, 1.f, 0.f, arrived ? .85f : .45f, z::stubCore);
    v.Box(left + size, oy, 4.f, 16.f, outColor, 1.f, 0.f, online ? .45f : 0.f, z::symbol);
    v.Box(left + size + 52.f, oy, 8.f, 22.f, outColor, 1.f, 0.f, arrived ? .85f : online ? .45f : 0.f, z::symbol);
    // The supply keeps sending charges down the IN pipe, a beat ahead of the first cell.
    const auto inPipe = [&](float d) { return Point{left - 62.f + d, iy}; };
    const auto outPipe = [&](float d) { return Point{left + size + d, oy}; };
    if (rushing) {
        if (rush < 0.f) charge(inPipe, (rush + 1.f) * 62.f, 9.f, .95f);
        else if (rush >= float(g.powered) && rush < float(g.powered) + 1.f)
            charge(outPipe, (rush - float(g.powered)) * 52.f, 9.f, .95f);
    } else if (!g.winner) {
        const unsigned phase = (g.now + 160u) % 480u;
        if (phase < 160u) charge(inPipe, phase / 160.f * 62.f, 6.5f, .95f);
    }

    // Floating popups (+CHG, SHORT -3.5S, HAZARD).
    for (const auto& pop : g.popups) {
        if (!pop.on) continue;
        const float fade = arcade::Fade(g.now - pop.at, 780u);
        if (fade <= 0.f) continue;
        const float y = pop.pos.y - 20.f * (1.f - fade);
        v.Text(pop.pos.x, full ? (std::max)(top + 8.f, y) : y, pop.text.data(), pop.rgb, fade * lights, .25f * fade);
    }

    // Footer & pointer reticle.
    if (!g.winner) {
        constexpr auto capHint = "ROUTE VIA ALL DIAMONDS";
        if (g.selected >= 0 && showPointer) v.Box(g.pointer.x, g.pointer.y, 5.5f, 5.5f, ink, .95f, pi * .25f, .85f, z::pointer);
        if (full) {
            v.layout = arcade::Terminal(width, height);
            constexpr float footer = 603;
            const auto prompt = g.shorted ? "OVERLOAD! DISCONNECT HAZARD" :
                                g.missingCap ? capHint :
                                showPointer ? "A TO TURN   IN > OUT" : "CLICK TO TURN   IN > OUT";
            const bool warning = g.shorted || g.missingCap;
            v.Text(460, footer, prompt, warning ? crimson : ink, warning ? 1.f : .88f,
                   g.shorted ? .2f * pulse : 0.f, 3, 412);
            if (g.required) v.Text(794, footer, "CAPS " + std::to_string(g.charged) + "/" + std::to_string(g.required),
                                   g.charged < g.required ? amber : ink, 1.f, 0.f, 3, 220);
            v.layout = board;
        }
        else if (g.shorted)
            v.Text(332.5f, 453.f, "OVERLOAD! DISCONNECT HAZARD", crimson, 1.f, .2f * pulse);
        else if (g.missingCap)
            v.Text(332.5f, 453.f, capHint, crimson);
        else
            v.Text(332.5f, 453.f,
                   g.required ? "CLICK: TURN   CAPS " + std::to_string(g.charged) + "/" + std::to_string(g.required)
                              : "CLICK TO TURN   IN > OUT",
                   g.required && g.charged < g.required ? amber : ink, .88f);
    }
    // Variable count, lowest priority if the pool fills. Keep all fixed boxes in their slots.
    for (int i = 0; i < spotCount; ++i)
        v.Box(spots[i].at.x, spots[i].at.y, spots[i].size, spots[i].size, ink, 1.f, 0.f, spots[i].white, z::effect);

    // A loss: a few rolling bars, then the whole picture sinks into the dark before the result.
    if (g.winner == 2) {
        v.layout = {width / 665.f, height / 476.f};
        v.Box(332.5f, 238.f, 665.f, 476.f, ink, .80f * brownout * brownout * (3.f - 2.f * brownout), 0.f, -1.f, z::veil);
        if (age < 300u)
            for (unsigned k = 0; k < 5; ++k) {
                const float by = float((k * 37u + age / 22u * 19u) % 101u) * .01f * 476.f;
                v.Box(332.5f, by, 665.f, k % 2 ? 2.f : 5.f, ink, .26f * arcade::Fade(age, 300u), 0.f, .9f, z::bars);
            }
    }
    return frame;
}
} // namespace helios

namespace bankshot {
inline arcade::Frame View(const Game& g, float width, float height, std::string_view win, std::string_view loss) {
    using namespace circuitview;
    arcade::Frame frame;
    Canvas v(frame, width, height);
    v.Effects(g, ink);
    if (g.winner == 2 || (g.winner == 1 && g.now - g.since >= 350)) {
        v.Result(g.winner, g.now - g.since - (g.winner == 1 ? 350 : 0), win, loss, ink);
        return frame;
    }

    const float pulse = .5f + .5f * std::sin(g.now * .008f);

    // Top HUD in restrained terminal phosphor + amber/crimson accents.
    v.Text(96.f, 22.f, "ROOM " + std::to_string(g.room) + "/3", ink, .92f);
    v.Text(332.5f, 22.f, "NODES " + std::to_string(g.leftAlive), amber, .96f);
    v.Text(568.f, 22.f, "SHOTS " + std::to_string(g.shots), g.shots <= 1 ? crimson : ink, .96f);

    // Sleek double-framed tactical arena (native terminal ink).
    const float wArena = right - left, hArena = bottom - top;
    const float cx = (left + right) * .5f, cy = (top + bottom) * .5f;
    for (float y : {top, bottom}) {
        v.Beam(cx, y, wArena + 2.f, 2.f, 0.f, ink, .65f);
        v.Beam(cx, y + (y == top ? -4.f : 4.f), wArena + 10.f, 1.f, 0.f, ink, .20f);
    }
    for (float x : {left, right}) {
        v.Beam(x, cy, hArena + 2.f, 2.f, pi * .5f, ink, .65f);
        v.Beam(x + (x == left ? -4.f : 4.f), cy, hArena + 10.f, 1.f, pi * .5f, ink, .20f);
    }
    // Corner anchor ticks.
    for (float x : {left, right})
        for (float y : {top, bottom}) {
            const float sxSign = x == left ? 1.f : -1.f;
            const float sySign = y == top ? 1.f : -1.f;
            v.Box(x + sxSign * 7.f, y, 14.f, 2.4f, ink, .92f, 0.f, .25f);
            v.Box(x, y + sySign * 7.f, 2.4f, 14.f, ink, .92f, 0.f, .25f);
        }

    // Wall bounce flashes.
    for (const auto& b : g.bounces) {
        if (!b.on) continue;
        const float fade = arcade::Fade(g.now - b.at, 280u);
        if (fade <= 0.f) continue;
        const float span = 12.f + 34.f * (1.f - fade);
        const unsigned bc = g.explosive ? amber : ink;
        v.Beam(b.pos.x, b.pos.y, span, 3.f * fade + 1.f, b.vertical ? pi * .5f : 0.f, bc, fade, .65f * fade);
        v.Box(b.pos.x, b.pos.y, 9.f * fade, 9.f * fade, bc, fade, pi * .25f, .85f);
    }

    const Point dir = g.flying ? g.path[0].dir : Aim(g);
    const bool ready = !g.cleared && !g.flying && !g.ChainPending();
    const int locked = ready ? LockedNode(g) : -1;

    // Aim ray + PER 9/10 ricochet optics preview.
    if (ready) {
        const auto preview = Trace(dir, 3);
        const auto& s0 = preview[0];
        const float a0 = std::atan2(s0.dir.y, s0.dir.x);
        for (float t = 38.f; t < s0.end; t += 18.f) {
            const Point p = s0.At(t);
            const float segFade = 0.85f - 0.30f * (t / (std::max)(s0.end, 1.f));
            v.Beam(p.x, p.y, 8.f, 2.f, a0, ink, segFade, .25f);
        }
        const Point hitWall = s0.At(s0.end);
        v.Box(hitWall.x, hitWall.y, 8.f, 8.f, ink, .92f, pi * .25f, .55f);

        // PER 9 (short) / PER 10 (~1/3 screen) ricochet bounce preview.
        const float rLen = g.RicochetPreviewLen();
        if (rLen > 0.f) {
            float used = 0.f;
            for (int si = 1; si <= 2 && used < rLen; ++si) {
                const auto& seg = preview[si];
                const float segLen = seg.end - seg.start;
                const float avail = (std::min)(rLen - used, segLen);
                const float aSeg = std::atan2(seg.dir.y, seg.dir.x);
                for (float d = 14.f; d < avail; d += 18.f) {
                    const Point p = seg.At(seg.start + d);
                    const float fade = (1.f - (used + d) / rLen) * 0.68f + 0.10f;
                    v.Beam(p.x, p.y, 7.f, 1.8f, aSeg, amber, fade, .20f);
                }
                used += avail;
                if (avail >= segLen && used < rLen) {
                    const Point cornerHit = seg.At(seg.end);
                    v.Box(cornerHit.x, cornerHit.y, 6.f, 6.f, amber, .75f, pi * .25f, .45f);
                }
            }
        }

        // V.A.T.S. target lock brackets snap to hovered node; else subtle crosshair.
        if (locked >= 0) {
            const Point lp = g.nodes[locked].pos;
            const float lr = g.Radius() + 4.f - 2.f * pulse;
            v.Corners(lp.x, lp.y, lr, 9.f, ink, .98f, .70f);
        } else {
            v.Corners(g.aim.x, g.aim.y, 12.f, 6.f, ink, .78f, .35f);
            v.Box(g.aim.x, g.aim.y, 3.f, 3.f, ink, .9f, 0.f, .6f);
        }
    } else if (g.flying) {
        const unsigned beamColor = g.explosive ? amber : ink;
        for (int si = 0; si < g.segments; ++si) {
            const auto& s = g.path[si];
            const float a = (std::max)(g.travel - 275.f, s.start), b = (std::min)(g.travel, s.end);
            if (a >= b) continue;
            v.Line(s.At(a), s.At(b), g.explosive ? 13.f : 10.f, beamColor, .22f);
            v.Line(s.At(a), s.At(b), g.explosive ? 4.2f : 3.2f, beamColor, 1.f, .45f);
            if (b == g.travel) {
                const Point p = s.At(b);
                if (g.explosive) v.Beam(p.x, p.y, 20.f, 20.f, pi * .25f, amber, .55f, .35f);
                v.Box(p.x, p.y, 10.5f, 10.5f, beamColor, 1.f, pi * .25f, .92f);
            }
        }
    }

    // Luck HE end-of-flight detonation shockwave.
    if (g.blastActive) {
        const float fade = arcade::Fade(g.now - g.blastAt, 380u);
        if (fade > 0.f) {
            const float r = luckBlastRadius * (1.f - fade * fade);
            for (int j = 0; j < 8; ++j) {
                const float a = j * pi * .25f;
                v.Beam(g.blastPos.x + std::cos(a) * r, g.blastPos.y + std::sin(a) * r, .78f * r, 3.2f,
                       a + pi * .5f, amber, fade, .55f * fade);
            }
            v.Box(g.blastPos.x, g.blastPos.y, 34.f * fade, 34.f * fade, amber, .65f * fade, pi * .25f, .90f);
        }
    }

    // Nodes (hollow 4-edge diamond + breathing inner core, ZERO Z-fighting!) & animated reactor links.
    for (int i = 0; i < g.count; ++i) {
        const auto& n = g.nodes[i];
        const float x = n.pos.x, y = n.pos.y;
        const unsigned color = n.reactor ? crimson : amber;
        if (n.gone) {
            const float fade = arcade::Fade(g.now - n.at, 320u);
            if (fade <= 0.f) continue;
            const float r = (n.reactor ? blastRadius : 42.f) * (1.f - fade);
            for (int j = 0; j < 8; ++j) {
                const float a = j * pi * .25f;
                v.Beam(x + std::cos(a) * r, y + std::sin(a) * r, .76f * r, 2.5f, a + pi * .5f, color, fade,
                       .45f * fade);
            }
            continue;
        }
        if (n.reactor) {
            for (int k = 0; k < g.count; ++k) {
                const auto& m = g.nodes[k];
                if (k != i && !m.gone && Distance(m.pos, n.pos) <= blastRadius) {
                    v.Line(n.pos, m.pos, 1.6f, crimson, .42f);
                    const float t = std::fmod(float((g.now + k * 210u) % 900u) / 900.f, 1.f);
                    const Point sp = n.pos + (m.pos - n.pos) * t;
                    v.Box(sp.x, sp.y, 5.f, 5.f, crimson, .92f, pi * .25f, .55f);
                }
            }
        }
        const float nPulse = .5f + .5f * std::sin(g.now * .0065f + i * 1.1f);
        const float r = g.Radius() * .82f;
        const bool isLocked = (i == locked);
        // Subtle ambient halo on beam layer (strictly behind boxes).
        v.Beam(x, y, r * 1.85f, r * 1.85f, pi * .25f, color, isLocked ? .20f : .08f + .07f * nPulse);
        // Reactor crosshairs on beam layer (strictly behind the breathing core -> zero Z-fighting!).
        if (n.reactor) {
            v.Beam(x, y, r * 2.5f, 2.4f, 0.f, crimson, .85f, .35f);
            v.Beam(x, y, r * 2.5f, 2.4f, pi * .5f, crimson, .85f, .35f);
        }
        // Hollow 4-edge diamond frame on box layer.
        v.DiamondFrame(x, y, r, 2.5f, color, 1.f, 0.f, n.armed ? .85f : isLocked ? .40f : 0.f);
        // Breathing inner core diamond cleanly centered inside the hollow frame.
        const float coreSize = (n.armed ? 11.5f : 6.5f + 4.0f * nPulse);
        const float coreAlpha = n.armed ? 1.f : .65f + .35f * nPulse;
        const float coreWhite = n.armed ? 1.f : .15f + .55f * nPulse;
        v.Box(x, y, coreSize, coreSize, color, coreAlpha, pi * .25f, coreWhite);
    }

    // Redesigned V.A.T.S. emitter turret (hollow 4-edge frame -> zero Z-fighting with shot pips!).
    const float recoil = (g.fired && g.now - g.fired < 160u) ? 7.f * arcade::Fade(g.now - g.fired, 160u) : 0.f;
    const float muzzleFlash = (g.fired && g.now - g.fired < 90u) ? arcade::Fade(g.now - g.fired, 90u) : 0.f;
    const float gunAngle = std::atan2(dir.y, dir.x);
    const Point perp{-dir.y, dir.x};
    const unsigned turretAccent = (g.flying && g.explosive) ? amber : ink;

    // Dual-rail barrel with recoil.
    const Point barrelMid = origin + dir * (17.f - recoil);
    for (float side : {-4.2f, 4.2f}) {
        const Point rail = barrelMid + perp * side;
        v.Box(rail.x, rail.y, 24.f, 2.5f, turretAccent, .95f, gunAngle, muzzleFlash * .75f);
    }
    const Point muzzle = origin + dir * (28.f - recoil);
    v.Box(muzzle.x, muzzle.y, 6.5f, 6.5f, turretAccent, 1.f, gunAngle + pi * .25f, .35f + .65f * muzzleFlash);

    // Armored emitter base & hollow housing frame.
    v.Beam(origin.x, origin.y, 34.f, 14.f, 0.f, ink, .12f);
    v.Box(origin.x, origin.y + 9.5f, 52.f, 4.5f, ink, .82f);
    v.Box(origin.x - 23.f, origin.y + 4.5f, 6.f, 8.f, ink, .68f);
    v.Box(origin.x + 23.f, origin.y + 4.5f, 6.f, 8.f, ink, .68f);
    v.RectFrame(origin.x, origin.y, 34.f, 14.f, 2.6f, ink, .95f);
    // Charge pips inside hollow turret window (1 pip per remaining shot).
    const int pipCount = (std::min)(g.shots, 3);
    for (int s = 0; s < pipCount; ++s) {
        const float px = origin.x + (s - (pipCount - 1) * .5f) * 8.f;
        v.Box(px, origin.y, 4.8f, 4.8f, g.shots == 1 ? crimson : turretAccent, 1.f, 0.f, .35f + .35f * pulse);
    }

    // Floating hit / chain / HE popups.
    for (const auto& pop : g.popups) {
        if (!pop.on) continue;
        const float fade = arcade::Fade(g.now - pop.at, 750u);
        if (fade <= 0.f) continue;
        v.Text(pop.pos.x, pop.pos.y - 22.f * (1.f - fade), pop.text.data(), pop.rgb, fade, .25f * fade);
    }

    if (g.cleared) v.pen.AddLabel({true, width * .5f, height * .5f, 1.f, "ROOM CLEAR"});
    v.Text(332.5f, 452.f,
           g.combo > 1 ? "CHAIN x" + std::to_string(g.combo) + (ready ? "   CLICK TO FIRE" : "")
           : ready     ? (locked >= 0 ? "TARGET LOCKED  /  FIRE" : "AIM  /  CLICK TO FIRE")
                       : (g.explosive ? "V.A.T.S.  /  HE PULSE" : "V.A.T.S.  /  PULSE"),
           g.combo > 1 || (g.flying && g.explosive) ? amber : ink, .90f);
    return frame;
}
} // namespace bankshot
