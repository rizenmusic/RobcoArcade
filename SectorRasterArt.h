#pragma once
#include "SectorHiveArt.h"

// RASTER «Прожектор»: a searchlight drum on a yoke, riding the ceiling rail on a trolley. Five
// louvres in front of the glass say what it is doing: ajar at rest, a slit on the lock, wide
// open on the shot, blinking on GRID. Every beam leaves the glass behind the drum and lands on
// the floor line in a white pool capped by a diamond that throws glyphs (1 0 * / \ |).
// Everything here reads the simulation and the clock; nothing advances gameplay or spends its
// random numbers.
namespace sector {
namespace art {

constexpr float kRailY = 55.f; // centre of the ceiling rail
constexpr float kSlotY = 73.f; // the slots of the seven lane emitters under the rail

template<std::size_t N>
std::array<Point, N> Oval(Point o, float rx, float ry, float rot = 0)
{
    std::array<Point, N> p{};
    for (std::size_t k = 0; k < N; ++k) {
        const float a = rot + k * tau / N;
        p[k] = {o.x + rx * std::cos(a), o.y + ry * std::sin(a)};
    }
    return p;
}

enum class Port { Idle, Charge, Lock, Fire };

struct Lamp {
    Port port = Port::Idle;
    float pan = 0;    // the drum turns toward its target, -0.6 .. 0.6 rad
    float open = .45f; // louvres: 0 shut .. 1 wide open
    float target = 0;
    Point lens{};
    unsigned rgb = kDanger; // beam colour
};

inline bool RasterOn(const Raster& r) { return r.active && r.index >= 0; }

inline Lamp RasterLamp(const Game& g, unsigned elapsed)
{
    const auto& r = g.raster;
    const auto& core = g.enemies[0];
    const bool on = RasterOn(r);
    const Laser mode = on ? r.mode() : Laser::Grid;
    const unsigned age = elapsed - r.start;
    const bool grid = on && mode == Laser::Grid, sweep = on && mode == Laser::Sweep;
    const bool lock = r.ray && !r.tracking && !r.fired;
    const bool fire = r.fired || r.flash || (r.wall > 0 && !r.ray) || r.scissorHot || (sweep && age >= 300);
    const bool charge = r.tracking || r.edges || (grid && !r.flash) || (r.scissor && !r.scissorHot) ||
                        (sweep && age < 300) || (!r.active && elapsed + 450 >= r.next);
    Lamp s;
    s.port = fire ? Port::Fire : lock ? Port::Lock : charge ? Port::Charge : Port::Idle;
    s.rgb = on && mode == Laser::Corridor ? kCorridor : kDanger;
    s.target = r.ray ? r.aim : r.scissor ? (r.scissorA + r.scissorB) * .5f : g.ship;
    s.pan = std::clamp((s.target - core.x) / 420.f, -.6f, .6f);
    if (g.hull * 2 <= g.maxHull) s.pan += (Hash(elapsed / 60, 3) - .5f) * .08f;
    s.lens = {core.x + std::sin(s.pan) * 12.f, core.y + 2.f};
    if (fire) s.open = 1;
    else if (lock) s.open = .3f;
    else if (r.tracking) s.open = .25f;
    else if (grid) s.open = elapsed % 240 < 120 ? .9f : .15f;
    else if (r.scissor) s.open = .2f;
    return s;
}

// Glyphs thrown off where a beam lands. Stateless: each slot replays a short arc every 420 ms.
inline void Spatter(Canvas c, Point at, unsigned elapsed, unsigned rgb, int count, unsigned salt)
{
    constexpr const char* bits[] = {"1", "0", "*", "/", "\\", "|"};
    for (int k = 0; k < count; ++k) {
        if (!c.Fits(0, 0, 2)) return;
        const unsigned clock = elapsed + k * 137u + salt * 53u;
        const unsigned seed = (clock / 420) * 7u + k + salt * 31u;
        const float u = (clock % 420) / 420.f;
        const float a = -1.5708f + (Hash(seed, 1) - .5f) * 2.5f;
        const float d = (22.f + 46.f * Hash(seed, 2)) * EaseOut(u);
        const Point p{at.x + std::cos(a) * d, at.y - 8 + std::sin(a) * d + 52.f * u * u};
        const bool hot = k % 2 == 1;
        c.TextBehind(p, bits[static_cast<int>(Hash(seed, 3) * 5.99f)], {hot ? rgb : 0u, .9f * (1 - u), hot ? .35f : .7f});
    }
}

// A beam's end: a hot diamond over the floor pool, so a beam never looks cut off.
inline void BeamCap(Canvas c, Point p, float size, unsigned rgb, unsigned elapsed)
{
    const float spin = .785398f + .22f * std::sin(elapsed * .021f);
    c.At(z::adds).Turned(p, size, size, spin, {rgb, 1, .45f});
    c.At(z::addsCore).Turned(p, size * .45f, size * .45f, spin, {0, 1, 1});
}

// A full beam from the glass to the floor line; r is the hit half-width at the ship's row.
// heat: 1 on the first frame of the shot, cooling to 0 over 90 ms (the beam starts fat and white).
inline void Ray(Canvas c, Point from, float x, float r, float heat, unsigned elapsed, unsigned rgb, unsigned salt)
{
    const Point to{x, kFloor};
    const float k = (to.y - from.y) / (std::max)(1.f, kDeck - from.y);
    const float beat = Pulse(elapsed, 70);
    c.At(z::halo).Line(from, to, r * (1.05f + .4f * heat), {rgb, .2f + .1f * heat});
    c.At(z::beam).Line(from, to, r * .6f, {rgb, .32f, .1f});
    for (float s : {-1.f, 1.f})
        c.At(z::beam + z::under).Line({from.x + s * 2, from.y}, {to.x + s * r * k, to.y}, 2.4f, {rgb, .95f, .2f});
    c.At(z::core).Line(from, to, 3.5f + 3.f * heat + beat, {0, .92f, 1});
    // Bars run down the beam: the light travels.
    const float flow = (elapsed % 260) / 260.f;
    if (c.Fits(10, 0)) for (int n = 0; n < 7; ++n) {
        const float u = (n + flow) / 7;
        c.At(z::beam + z::under * .5f).Rect(Mix(from, to, u), 6 + (2 * r * k - 6) * u, 2.2f, {rgb, .55f, .45f});
    }
    c.At(z::core + z::under).Rect({to.x, to.y - 3}, 2 * r * k, 7, {0, 1, .9f});
    Flash(c.At(z::adds - z::under), {to.x, to.y - 6}, r * (.75f + .25f * beat), {rgb, 1, .6f});
    BeamCap(c, {to.x, to.y - 4}, 15, rgb, elapsed);
    Spatter(c, to, elapsed, rgb, 5, salt);
}

// Two thin lines from the floor: the exact edges of a hit width.
inline void Ticks(Canvas c, float x, float r, Ink ink)
{
    for (float s : {-1.f, 1.f}) c.Rect({x + s * r, kDeck - 18}, 3, 18, ink);
}

template<class Text>
void DrawRaster(Canvas cv, const Game& g, unsigned elapsed, Text text)
{
    const auto& r = g.raster;
    const auto& core = g.enemies[0];
    const float x = core.x, y = core.y;
    const bool on = RasterOn(r);
    const Laser mode = on ? r.mode() : Laser::Grid;
    const unsigned age = elapsed - r.start;
    const bool angry = g.hull * 2 <= g.maxHull;
    const float flash = elapsed < g.flashUntil ? .95f : -1.f;
    const float blink = elapsed % 160 < 80 ? .85f : .4f;
    const Lamp L = RasterLamp(g, elapsed);
    constexpr const char* names[] = {"GRID", "HUNT", "CRUSH", "SWEEP", "SCISSOR", "CORRIDOR"};
    static_assert(std::size(names) == kLaserModes);
    text(605, 19, on ? names[static_cast<int>(mode)] : "COOL", 1);
    const Canvas zone = cv.At(z::zone), halo = cv.At(z::halo);
    const float top = kSlotY + 3, bottom = kFloor, mid = (top + bottom) * .5f, tall = bottom - top;

    // 1. The ceiling rail and its seven lane emitters. GRID fires from their slots.
    const bool grid = on && mode == Laser::Grid;
    const unsigned part = grid ? age % r.period : 0;
    const float warn = grid ? std::clamp(part / static_cast<float>(r.period - kGridFlash), 0.f, 1.f) : 0.f;
    const auto R = [](int k) { return z::core + k / 64.f; };
    cv.At(R(1)).Rect({kWidth / 2, kRailY - 6}, kWidth, 3, {0, 1, -.25f});
    cv.At(R(2)).Rect({kWidth / 2, kRailY}, kWidth, 9, {0, 1, -.84f});
    cv.At(R(3)).Rect({kWidth / 2, kRailY + 5.5f}, kWidth, 3.4f, {0, 1, -.1f});
    for (int i = 0; i < 7; ++i) {
        const float cx = (i + .5f) * kLane;
        const bool hot = grid && !r.gap(i);
        cv.At(R(2)).Rect({cx, kSlotY - 6}, 32, 10, {0, 1, -.15f});
        cv.At(R(3)).Rect({cx, kSlotY - 6}, 30, 8, {0, 1, -.62f});
        cv.At(R(4)).Rect({cx, kSlotY}, 22, 4.4f, {0, 1, grid ? -.92f : -.55f});
        if (!grid) continue;
        const float open = hot ? (r.flash ? 1.f : std::clamp(warn * 1.25f, 0.f, 1.f)) : 0.f;
        if (hot) cv.At(R(5)).Rect({cx, kSlotY}, 20 * open, 3, {r.flash ? kDanger : kGold, 1, r.flash ? .35f : .05f});
        else cv.At(R(5)).Rect({cx, kSlotY}, 7, 2, {kSafe, 1, .1f});
        for (float s : {-1.f, 1.f}) cv.At(R(6)).Rect({cx + s * (5.5f + 9 * open), kSlotY}, 10, 4.4f, {0, 1, -.35f});
    }
    // Before the grid steps, gold chevrons run along the rail the way it will move.
    if (grid && r.count > 1 && age < r.period && part + 480 > r.period && cv.Fits(0, 30)) {
        const float d = static_cast<float>(r.direction);
        for (int k = 0; k < 12; ++k) {
            const float cx = std::fmod(std::fmod(elapsed * .22f * d + k * 80.f, 960.f) + 960.f, 960.f) - 20.f;
            cv.At(R(5)).Line({cx - 3 * d, kRailY - 3.5f}, {cx + 3 * d, kRailY}, 1.7f, {kGold, .9f, .1f});
            cv.At(R(5)).Line({cx + 3 * d, kRailY}, {cx - 3 * d, kRailY + 3.5f}, 1.7f, {kGold, .9f, .1f});
        }
    }

    // 2. GRID: the five live lanes warm up, then fire from slot to floor.
    if (grid) for (int i = 0; i < 7; ++i) {
        const float cx = (i + .5f) * kLane;
        if (r.gap(i)) {
            FloorBrackets(zone, cx, kLane * .4f, {kSafe, 1, .2f});
            continue;
        }
        if (!r.flash) {
            zone.Rect({cx, mid}, kLane, tall, {kDanger, .035f + .06f * warn});
            for (float s : {-1.f, 1.f}) halo.Rect({cx + s * kLane * .45f, mid}, 1.6f, tall, {kDanger, .2f + .35f * warn});
            zone.Rect({cx, kFloor}, kLane - 2, 4, {kDanger, 1, 0});
            continue;
        }
        halo.Rect({cx, mid}, kLane, tall, {kDanger, .15f});
        for (int k = 0; k < 3; ++k)
            cv.At(z::beam).Rect({cx, top + std::fmod(elapsed * .5f + k * tall / 3, tall)}, kLane * .84f, 3, {kDanger, .3f, .15f});
        for (float s : {-1.f, 1.f}) cv.At(z::beam + z::under).Rect({cx + s * kLane * .45f, mid}, 6, tall, {kDanger, 1, .1f});
        cv.At(z::core).Rect({cx, mid}, 7 + 7 * std::fabs(std::sin(elapsed * .04f + i)), tall, {0, .7f, 1});
        cv.At(z::core + z::under).Rect({cx, kSlotY + 1}, 24, 6, {0, 1, 1});
        zone.Rect({cx, kFloor}, kLane - 2, 9, {kDanger, 1, .5f});
        BeamCap(cv, {cx, kFloor - 4}, 13, kDanger, elapsed + i * 37u);
        Spatter(cv, {cx, kFloor}, elapsed, kDanger, 2, i);
    }

    // 3. CRUSH: the stop lines show from the first frame; stripes mark the floor the walls take.
    if (on && mode == Laser::Crush) {
        for (float s : {-1.f, 1.f}) {
            const float stop = s < 0 ? kColumn : kWidth - kColumn;
            const float from = s < 0 ? 0.f : kWidth - kColumn;
            if (cv.Fits(20, 0)) for (float hx = from + 6; hx < from + kColumn; hx += 14)
                zone.Turned({hx, kFloor}, 9, 3, -.8f, {kGold, .75f, 0});
            halo.Rect({stop, kFloor - 6}, 2.6f, 16, {kGold, 1, .1f});
            if (r.edges) {
                halo.Rect({s < 0 ? kColumn * .5f : kWidth - kColumn * .5f, mid}, kColumn, tall, {kDanger, blink * .12f});
                for (float v : {-1.f, 1.f})
                    halo.Line({stop + s * 46, kDeck - 40 + v * 12}, {stop + s * 26, kDeck - 40}, 4, {0, 1, elapsed % 200 < 100 ? .8f : .2f});
            }
        }
        if (r.wall > 0) for (float s : {-1.f, 1.f}) {
            const float edge = s < 0 ? r.wall : kWidth - r.wall;
            const float cx = s < 0 ? edge * .5f : (edge + kWidth) * .5f;
            halo.Rect({cx, mid}, r.wall, tall, {kDanger, .12f});
            for (int k = 0; k < 4; ++k)
                cv.At(z::beam).Rect({cx, top + std::fmod(elapsed * .4f + k * tall / 4, tall)}, r.wall, 2.4f, {kDanger, .26f, .1f});
            cv.At(z::beam + z::under).Rect({edge, mid}, 8 + 4 * Pulse(elapsed, 90), tall, {kDanger, 1, .05f});
            cv.At(z::core).Rect({edge, mid}, 3, tall, {0, 1, 1});
            cv.At(z::core + z::under).Rect({edge, kSlotY + 1}, 14, 8, {0, 1, 1});
            BeamCap(cv, {edge, kFloor - 4}, 14, kDanger, elapsed);
            Spatter(cv, {edge, kFloor}, elapsed, kDanger, 2, s < 0 ? 11u : 12u);
        }
    }

    // 4. SWEEP: horizontal bands with a gap; diamonds cap the gap edges, the gap is marked below.
    for (std::size_t i = 0; i < r.bands.size(); ++i) {
        const auto& b = r.bands[i];
        if (b.halfGap <= 0) continue;
        const float a = b.x - b.halfGap, c = b.x + b.halfGap;
        for (const auto& [lo, hi] : {std::pair{0.f, a}, std::pair{c, kWidth}}) {
            if (hi - lo < 1) continue;
            halo.Rect({(lo + hi) * .5f, b.y}, hi - lo, 16, {kDanger, .3f});
            cv.At(z::beam).Rect({(lo + hi) * .5f, b.y}, hi - lo, 6, {kDanger, 1, .1f});
            cv.At(z::core).Rect({(lo + hi) * .5f, b.y}, hi - lo, 2.4f, {0, 1, 1});
        }
        for (float e : {a, c}) {
            cv.At(z::adds - z::under).Rect({e, b.y}, 2, 26, {kMirror, 1, .2f});
            BeamCap(cv, {e, b.y}, 12, kDanger, elapsed + static_cast<unsigned>(i) * 50u);
        }
        for (float wx : {6.f, kWidth - 6})
            cv.At(z::adds - z::under).Rect({wx, b.y}, 12, 22, {0, 1, .3f});
        const float seen = .35f + .6f * std::clamp((b.y - 100.f) / (kDeck - 100.f), 0.f, 1.f);
        FloorBrackets(zone, b.x, b.halfGap - 14, {kSafe, seen, .2f});
        for (int k = 0; k < 2; ++k) {
            const float cy = kDeck - 44 + k * 9 + std::fmod(elapsed / 60.f, 9.f);
            zone.Line({b.x - 6, cy - 3}, {b.x, cy + 2}, 2, {kSafe, seen * .8f, .1f});
            zone.Line({b.x, cy + 2}, {b.x + 6, cy - 3}, 2, {kSafe, seen * .8f, .1f});
        }
    }

    // 5. SCISSOR and CORRIDOR: scan the footprint, then two beams from the glass.
    if (r.scissor) {
        const bool corridor = mode == Laser::Corridor;
        const unsigned col = L.rgb;
        const float safeLeft = r.scissorA + r.scissorRadius, safeRight = r.scissorB - r.scissorRadius;
        const float shelter = kMargin + kEdgeRoom;
        if (!r.scissorHot) {
            const float u = static_cast<float>(age) / kScissorWarn;
            const auto scan = [&](float lo, float hi) {
                zone.Rect({(lo + hi) * .5f, mid}, hi - lo, tall, {col, .06f + .05f * u});
                const float sy = top + tall * std::fmod(u * 2, 1.f);
                halo.Rect({(lo + hi) * .5f, sy}, hi - lo, 3.5f, {col, .8f, .4f});
                for (int k = 0; k < 4; ++k) halo.Rect({(lo + hi) * .5f, sy - 6 - 6.f * k}, hi - lo, 4, {col, .22f - .05f * k});
            };
            if (corridor) {
                scan(0, safeLeft);
                scan(safeRight, kWidth);
            } else {
                scan(shelter, kWidth - shelter);
            }
            for (float side : {-1.f, 1.f}) {
                const float dir = corridor ? -side : side;
                const float edge = corridor ? (side < 0 ? safeLeft : safeRight) : (side < 0 ? shelter : kWidth - shelter);
                for (int i = 0; i < 2; ++i) {
                    const float tip = edge + dir * (13 + 15 * i + 7 * std::fmod(3 * u, 1.f));
                    for (float dy : {-9.f, 9.f})
                        cv.At(z::core).Line({tip - dir * 8, kDeck - 48 + dy}, {tip, kDeck - 48}, 3.5f, {kSafe, 1, .25f});
                }
            }
        }
        if (corridor) {
            halo.Rect({(safeLeft + safeRight) * .5f, kFloor + 1}, safeRight - safeLeft, 4, {kSafe, .85f, .3f});
        } else {
            for (float centre : {shelter * .5f, kWidth - shelter * .5f}) halo.Rect({centre, kFloor + 1}, shelter, 4, {kSafe, .85f, .3f});
        }
        unsigned salt = 20;
        for (float sxPos : {r.scissorA, r.scissorB}) {
            const Point to{sxPos, kFloor};
            if (r.scissorHot) {
                cv.At(z::halo).Line(L.lens, to, 26, {col, .3f});
                cv.At(z::beam).Line(L.lens, to, 12, {col, .75f, .1f});
                cv.At(z::core).Line(L.lens, to, 4.5f, {0, .95f, 1});
                zone.Rect({sxPos, kFloor - 9}, r.scissorRadius * 2, 10, {col, .9f, .25f});
                Flash(cv.At(z::adds - z::under), {sxPos, kFloor - 6}, 20, {col, 1, .6f});
                BeamCap(cv, {sxPos, kFloor - 4}, 14, col, elapsed + salt);
                Spatter(cv, to, elapsed, col, 3, salt);
            } else {
                zone.Line(L.lens, to, 1.6f, {col, blink, .1f});
                zone.Rect({sxPos, kFloor}, r.scissorRadius * 2, 4.5f, {col, blink, 0});
            }
            ++salt;
        }
    }

    // 6. HUNT (and CRUSH's closing shots): a gold trace while it tracks, a red dashed lock, the beam.
    if (r.ray) {
        const unsigned col = r.tracking ? kGold : kDanger;
        const float lo = (std::max)(0.f, r.aim - r.radius), hi = (std::min)(kWidth, r.aim + r.radius);
        if (r.fired) {
            const unsigned clock = age - (mode == Laser::Crush ? kCrushClose : 0u);
            const unsigned shot = clock % r.period + kRayFlash - r.period;
            Ray(cv, L.lens, r.aim, r.radius, 1.f - Progress(shot, 90), elapsed, kDanger, 30);
            // Bits stream down the beam toward the floor.
            const float flow = (elapsed % 68) / 68.f;
            for (int i = 0; i < 6 && cv.Fits(0, 0, 8); ++i) {
                const float u = (i + flow) / 6;
                cv.TextBehind(Mix(L.lens, {r.aim, kFloor}, .2f + .75f * u), ((elapsed / 45 + i * 7) % 5 < 2) ? "0" : "1", {kGold, .85f});
            }
        } else if (r.tracking) {
            zone.Line(L.lens, {r.aim, kFloor}, 1.6f, {kGold, .85f, .1f});
            Ticks(zone, r.aim, r.radius + 5 * Pulse(elapsed, 120), {kGold, .9f, .1f});
        } else {
            Dashed(cv.At(z::zone - z::under), L.lens, {r.aim, kFloor}, 16, 2, {kDanger, .95f, .1f}, elapsed / 90.f);
            Ticks(zone, r.aim, r.radius, {kDanger, .9f, .1f});
        }
        zone.Rect({(lo + hi) * .5f, kFloor}, hi - lo, 5, {col, 1, 0});
    }

    // 7. The searchlight. Trolley on the rail, mast, U-yoke, and the drum turning on the yoke.
    const auto D = [](int k) { return z::backing + k / 32.f; };
    const Plate pl{cv, {{x, y}, 1, 0, 1, 1}};
    const auto lit = [&](float v) { return Ink{0, 1, (std::max)(v, flash)}; };
    // Two wheels run in the rail's channel and turn with the trolley's travel.
    const float railY = kRailY - y;
    for (float s : {-1.f, 1.f}) {
        pl.Box(D(0), {s * 10, railY}, 7, 7, {0, 1, -.1f});
        cv.At(D(1)).Turned({x + s * 10, kRailY}, 4, 4, x / 4.f, {0, 1, .45f});
        pl.Box(D(2), {s * 10, railY}, 1.6f, 1.6f, {0, 1, -.8f});
    }
    pl.Box(D(0), {0, railY + 8}, 34, 9, {0, 1, .05f});
    pl.Box(D(1), {0, railY + 8}, 32, 7, {0, 1, -.62f});
    pl.Box(D(0), {0, (railY + 12 - 46) * .5f}, 6, -46 - railY - 12, {0, 1, -.78f});
    pl.Box(D(1), {0, (railY + 12 - 46) * .5f}, 2.4f, -46 - railY - 12, {0, 1, -.1f});
    // The yoke, filled in three convex pieces and outlined lit from above.
    constexpr std::array<Point, 6> bar{{{-56, -47}, {56, -47}, {60, -41}, {60, -39}, {-60, -39}, {-60, -41}}};
    pl.Fill(D(2), bar, 2, {0, 1, -.68f});
    for (float s : {-1.f, 1.f}) {
        const std::array<Point, 5> arm{{{s * 47, -39}, {s * 60, -39}, {s * 60, 3}, {s * 53, 8}, {s * 47, 3}}};
        pl.Fill(D(2), arm, 4, {0, 1, -.68f});
    }
    {
        constexpr std::array<Point, 12> yoke{{{-56, -47}, {56, -47}, {60, -41}, {60, 3}, {53, 8}, {47, 3},
                                              {47, -39}, {-47, -39}, {-47, 3}, {-53, 8}, {-60, 3}, {-60, -41}}};
        constexpr float light[12] = {.4f, .3f, .1f, -.1f, -.1f, -.05f, -.25f, -.05f, -.1f, -.1f, .1f, .3f};
        for (int k = 0; k < 12; ++k) pl.Edge(D(3) + k / 1024.f, yoke[k], yoke[(k + 1) % 12], 2.6f, lit(light[k]), true);
    }
    pl.Box(D(3), {0, -44}, 18, 5, lit(.05f));
    pl.Box(D(4), {0, -44}, 10, 2, {0, 1, .62f});
    // The drum: back rim, the side of the cylinder with its ribs, the face, the glass.
    constexpr float Rd = 34;
    const float c = std::cos(L.pan), sn = std::sin(L.pan), cx = sn * 12, bx = cx - sn * 24;
    pl.Fill(D(5), Oval<12>({bx, 0}, Rd * c, Rd), 8, {0, 1, -.84f});
    pl.Box(D(6), {(bx + cx) * .5f, 0}, std::fabs(cx - bx) + 1, 2 * Rd - 2, {0, 1, -.74f});
    for (int k = 1; k < 4; ++k) pl.Box(D(7), {bx + (cx - bx) * k / 4.f, 0}, 1.4f, 2 * Rd - 8, {0, 1, -.45f});
    const auto face = Oval<12>({cx, 0}, Rd * c, Rd, tau / 24);
    pl.Fill(D(8), face, 8, {0, 1, -.55f});
    pl.Hull(D(9), face, 3, .12f, flash, true);
    pl.Fill(D(10), Oval<12>({cx, 0}, (Rd - 6) * c, Rd - 6), 7, {0, 1, -.95f});
    Ink glass{0, 1, -.35f};
    if (L.port == Port::Fire) glass = {0, 1, 1};
    else if (L.port == Port::Charge) glass = {kGold, 1, -.1f + .3f * std::sin(elapsed * .012f)};
    else if (L.port == Port::Lock) glass = {kDanger, 1, -.1f};
    if (flash > 0) glass.light = (std::max)(glass.light, .6f);
    pl.Fill(D(11), Oval<12>({cx, 0}, (Rd - 11) * c, Rd - 11), 6, glass);
    if (cv.Fits(0, 10)) {
        const auto ring = Oval<8>({cx, 0}, (Rd - 17) * c, Rd - 17, tau / 16);
        for (int k = 0; k < 8; ++k) pl.Edge(D(12), ring[k], ring[(k + 1) % 8], 1.1f, {0, .6f, -.6f}, true);
    }
    // Louvres: dark slats across the glass with a lit top edge.
    for (int k = 0; k < 5; ++k) {
        const float ly = -22.f + k * 11, half = std::sqrt((std::max)(0.f, (Rd - 6) * (Rd - 6) - ly * ly)) * c;
        const float th = 12 + (1.6f - 12) * L.open;
        if (angry && k == 3) {
            cv.At(D(13)).Turned({x + cx + half * .3f, y + ly + 6}, 2 * half * .9f, 3, .35f, {0, 1, -.5f});
            continue;
        }
        pl.Box(D(13), {cx, ly}, 2 * half, th, {0, 1, -.62f});
        pl.Box(D(14), {cx, ly - th * .5f + .6f}, 2 * half, 1, {0, 1, .08f});
    }
    for (float s : {-1.f, 1.f}) {
        const float ex = cx + s * Rd * c;
        pl.Edge(D(13), {ex, -9}, {ex + s * 6, -9}, 2.2f, lit(-.05f));
        pl.Edge(D(13), {ex + s * 6, -9}, {ex + s * 6, 9}, 2.2f, lit(-.05f));
        pl.Edge(D(13), {ex + s * 6, 9}, {ex, 9}, 2.2f, lit(-.05f));
        pl.Rivet(D(15), {s * 53, 0}, .85f);
    }
    if (angry) {
        // A crack across the glass; sparks drip from it.
        constexpr Point crack[] = {{-12, -20}, {-4, -8}, {-10, 2}, {-2, 14}};
        for (int k = 0; k < 3; ++k)
            Seg(cv.At(D(16)), {x + cx + crack[k].x * c, y + crack[k].y}, {x + cx + crack[k + 1].x * c, y + crack[k + 1].y}, 1.3f, {0, 1, .7f});
        for (int k = 0; k < 3; ++k) {
            const float u = ((elapsed + k * 300u) % 900u) / 900.f;
            cv.At(D(16)).Rect({x + cx - 6 * c + k * 3, y + 14 + 30 * u}, 1.6f, 3, {0, .6f * (1 - u), .6f});
        }
    }
    // The shot leaves the glass: a flare covers where every beam starts.
    if (L.port == Port::Fire) {
        Flash(cv.At(z::pupil), L.lens, 20, {0, .9f, 1});
        cv.At(z::pupil + z::under).Turned(L.lens, 9, 9, .785398f, {L.rgb, 1, .7f});
    }
    if (elapsed < g.flashUntil) Flash(cv.At(z::pupil + z::under), {x, y}, 46, {0, Progress(g.flashUntil - elapsed, 65), 1});
}

// One stroke of RASTER's print of the ship: bright above the scan line, faint below it.
inline void Printed(Canvas c, Point a, Point b, float scan, Ink done, Ink todo)
{
    if (a.y > b.y) std::swap(a, b);
    if (b.y <= scan) return c.Line(a, b, 2, done);
    if (a.y >= scan) return c.Line(a, b, 2, todo);
    const Point m = Mix(a, b, (scan - a.y) / (b.y - a.y));
    c.Line(a, m, 2, done);
    c.Line(m, b, 2, todo);
}

// The room: a faint registration grid, the light cone hunting for the ship, the boss printing
// the player's ship line by line, rail bolts and a lane ruler under the deck.
inline void RasterFx(Canvas c, const Game& g, unsigned elapsed)
{
    const unsigned age = elapsed - g.waveAt;
    const Lamp L = RasterLamp(g, elapsed);
    const Canvas deep = c.At(.625f), bg = c.At(.75f);
    if (c.Fits(12, 0)) Gradient(deep, {kWidth / 2, kHudY + 90}, kWidth, 160, 6, {0, .06f}, .005f);
    // The cone of light, always on the target: a fan of soft strokes, brightest at the glass.
    if (c.Fits(4, 16)) {
        const Ink ray{L.port == Port::Lock ? kDanger : 0u, L.port == Port::Fire ? .035f : .022f, .2f};
        for (int k = -4; k <= 4; ++k) c.At(.6875f).Line(L.lens, {L.target + k * 15.f, kFloor}, 18, ray);
    }
    if (bg.Fits(40, 0)) {
        for (float gx = 46; gx < kWidth; gx += 46) bg.Rect({gx, (kSlotY + kDeck) * .5f + 6}, 1, kDeck - kSlotY, {0, .04f});
        for (float gy = 116; gy < kDeck; gy += 46) bg.Rect({kWidth / 2, gy}, kWidth, 1, {0, .04f});
    }
    if (bg.Fits(30, 0)) for (float bx = 23; bx < kWidth; bx += 46) bg.Rect({bx, kRailY}, 2.2f, 2.2f, {0, .7f, -.4f});
    for (const Point p : {Point{30, 104}, Point{890, 104}, Point{30, 552}, Point{890, 552}}) {
        if (!bg.Fits(8, 14)) break;
        Ring(bg, p, 7, 1.2f, {0, .2f}, 8);
        bg.Rect(p, 24, 1.2f, {0, .2f});
        bg.Rect(p, 1.2f, 24, {0, .2f});
    }
    // RASTER prints the player's ship, one scan line at a time.
    if (bg.Fits(4, 28, 4)) {
        constexpr float k = 5, ox = 250, oy = 345;
        const float u = (age % 12000) / 12000.f, scan = oy - 19 * k + (30 * k) * u;
        const Ink done{0, .15f}, todo{0, .035f};
        for (float s : {-1.f, 1.f}) {
            const Point nose{ox, oy - 19 * k}, tip{ox + s * 19.5f * k, oy + 8.5f * k}, notch{ox + s * 14.5f * k, oy + 11 * k};
            const Point pod{ox + s * 6.5f * k, oy + 5.5f * k}, tail{ox, oy + 8.5f * k};
            Printed(bg, nose, tip, scan, done, todo);
            Printed(bg, tip, notch, scan, done, todo);
            Printed(bg, notch, pod, scan, done, todo);
            Printed(bg, pod, tail, scan, done, todo);
            Printed(bg, {ox + s * 13 * k, oy + 4 * k}, {ox + s * 13 * k, oy - 3.5f * k}, scan, done, todo);
        }
        Printed(bg, {ox, oy - 13 * k}, {ox, oy + 3 * k}, scan, done, todo);
        bg.Rect({ox, scan}, 230, 1.6f, {0, .32f, .2f});
        constexpr const char* steps[] = {"PROFILE 00%", "PROFILE 10%", "PROFILE 20%", "PROFILE 30%", "PROFILE 40%",
                                         "PROFILE 50%", "PROFILE 60%", "PROFILE 70%", "PROFILE 80%", "PROFILE 90%"};
        bg.TextBehind({ox, oy + 11 * k + 26}, steps[static_cast<int>(u * 10) % 10], {0, .26f});
    }
    // Lane ruler under the deck: tall ticks on the lane borders.
    for (int i = 0; i <= 40 && bg.Fits(10, 0); i += 2) {
        const float rx = i * kWidth / 40;
        const bool lane = std::fabs(std::remainder(rx, kLane)) < 12;
        bg.Rect({rx, kDeck + 36}, 1.2f, lane ? 8.f : 3.f, {0, .22f});
    }
}

} // namespace art
} // namespace sector
