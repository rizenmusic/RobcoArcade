#pragma once
#include "SectorArt.h"
#include <cstdio>

// SENTRY art, the shared BeamStrike look and helpers COIL uses too. Everything here reads the
// simulation and the clock; nothing advances gameplay or spends its random numbers.
namespace sector {
namespace art {

using Point = arcade::gfx::Point; // never a Point from a host's global namespace
constexpr float kFloor = kDeck + 22; // the floor line the danger and safe marks sit on

inline Point Mix(Point a, Point b, float u) { return {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u}; }

// Overshoots a little and settles: for parts that slam into place.
inline float Back(float u)
{
    u = std::clamp(u, 0.f, 1.f) - 1.f;
    return 1.f + 2.70158f * u * u * u + 1.70158f * u * u;
}

// 0..1 from a small integer hash: repeatable sparks and bolt shapes without the game RNG.
inline float Hash(unsigned a, unsigned b)
{
    unsigned h = a * 2654435761u ^ (b + 0x9E3779B9u + (a << 6) + (a >> 2));
    h ^= h >> 15;
    h *= 2246822519u;
    h ^= h >> 13;
    return static_cast<float>(h % 10007u) / 10006.f;
}

// Width over a strike's hot life: white-hot and fat on the first frames, settling,
// then thinning away. The faint halo the callers draw never shrinks below the hit size.
inline float StrikeWidth(unsigned age, unsigned life)
{
    if (age < 45) return 1.5f - 0.5f * age / 45.f;
    const unsigned tail = (std::min)(70u, life / 3);
    if (age + tail > life) return (std::max)(0.2f, static_cast<float>(life - (std::min)(age, life)) / tail);
    return 1.f;
}

// A jagged bolt from a to b, redrawn every 48 ms; the ends never move, so it always leaves
// the hand and lands on the mark. Halo, body and white core sit on three depths.
inline void Bolt(Canvas c, Point a, Point b, int segs, float amp, float width, unsigned rgb,
                 unsigned seed, float alpha, float heat, bool halo, int fork = 0)
{
    if (segs < 1 || alpha <= 0 || !c.Fits(0, (segs + 2 * fork) * (halo ? 3 : 2) + 1)) return;
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float len = (std::max)(1.f, std::hypot(dx, dy));
    const Point n{-dy / len, dx / len};
    const Canvas glow = c.At(c.depth - z::under), hot = c.At(c.depth + z::under);
    const auto seg = [&](Point p, Point q, float w) {
        if (halo) glow.Line(p, q, w * 2.8f, {rgb, alpha * 0.16f});
        c.Line(p, q, w, {rgb, alpha, heat * 0.6f});
        hot.Line(p, q, (std::max)(1.5f, w * 0.38f), {rgb, alpha, 1});
    };
    std::array<Point, 12> pts{};
    segs = (std::min)(segs, 11);
    pts[0] = a;
    for (int k = 1; k <= segs; ++k) {
        const float u = static_cast<float>(k) / segs;
        const float j = (Hash(seed, k) * 2.f - 1.f) * 0.6f + (k % 2 ? 0.55f : -0.55f);
        const float off = k == segs ? 0.f : j * amp * (0.35f + 0.65f * std::sin(u * 3.141593f));
        pts[k] = {a.x + dx * u + n.x * off, a.y + dy * u + n.y * off};
        seg(pts[k - 1], pts[k], width);
    }
    for (int f = 0; f < fork; ++f) {
        const int k = 1 + static_cast<int>(Hash(seed, 50 + f) * (segs - 1));
        const float side = Hash(seed, 70 + f) < 0.5f ? -1.f : 1.f;
        const Point p = pts[k];
        const Point q{p.x + (dx * 0.12f + n.x * side * len * 0.12f), p.y + (dy * 0.12f + n.y * side * len * 0.12f)};
        const Point r{q.x + dx * 0.08f + n.x * side * amp, q.y + dy * 0.08f + n.y * side * amp};
        seg(p, q, width * 0.55f);
        seg(q, r, width * 0.4f);
    }
}

// Turned square: prisms, shells, rivets.
inline void Diamond(Canvas c, Point p, float size, float angle, Ink ink)
{
    c.Turned(p, size, size, angle, ink);
}

// Four streaks closing on a point: energy gathering before a shot (anticipation).
inline void Gather(Canvas c, Point p, float u, float reach, float spin, Ink ink)
{
    if (!c.Fits(0, 4)) return;
    const float r = 5.f + reach * (1.f - u);
    for (int k = 0; k < 4; ++k) {
        const float a = spin + u * 1.4f + k * tau * 0.25f;
        const Point o{p.x + std::cos(a) * r, p.y + std::sin(a) * r};
        const Point i{p.x + std::cos(a) * (r - 8.f), p.y + std::sin(a) * (r - 8.f)};
        c.Line(o, i, 2.2f, ink);
    }
}

// Every BeamStrike: Railer, Pincer and SENTRY's Prism Cross. The beam always reaches the
// floor line and lands in an impact pool, so its end never hangs in the air.
inline void BeamStrikes(Canvas c, const Game& g, unsigned elapsed)
{
    constexpr float S = kScale;
    for (const auto& b : g.beams) {
        if (!b.on) continue;
        const bool via = b.viaY > 0;
        const Point from{b.fromX, b.fromY}, mid = via ? Point{b.viaX, b.viaY} : from;
        const float k = (kFloor - mid.y) / (std::max)(1.f, kDeck - mid.y);
        const Point end{mid.x + (b.toX - mid.x) * k, kFloor};
        if (elapsed < b.fireAt) {
            const float u = Progress(elapsed - b.start, b.fireAt - b.start);
            const bool late = u > 0.7f;
            const unsigned col = late ? kDanger : kGold;
            const float a = late ? (elapsed % 140 < 70 ? 0.85f : 0.32f) : 0.3f + 0.4f * u;
            const Canvas zone = c.At(z::zone - z::under);
            if (via) zone.Line(from, mid, 2.f, {col, a});
            zone.Line(mid, end, 2.2f, {col, a});
            // A spark runs along the path so its direction reads before it fires.
            const float l1 = via ? std::hypot(mid.x - from.x, mid.y - from.y) : 0.f;
            const float l2 = std::hypot(end.x - mid.x, end.y - mid.y);
            const float run = static_cast<float>((elapsed - b.start) % 420) / 420.f * (l1 + l2);
            const Point dot = run < l1 ? Mix(from, mid, run / (std::max)(1.f, l1)) : Mix(mid, end, (run - l1) / (std::max)(1.f, l2));
            c.At(z::zone).Rect(dot, 5, 5, {col, a, 0.7f});
            // The floor mark is exact; the brackets close in on it as the shot nears.
            c.At(z::zone).Rect({b.toX, kDeck + 20}, b.radius * 2, 4, {col, 1, 0});
            const float hw = b.radius * (1.f + 1.4f * (1.f - u));
            for (float s : {-1.f, 1.f}) c.At(z::zone).Rect({b.toX + s * hw, kDeck + 14}, 3, 13, {col, a, 0.3f});
            if (via) {
                Diamond(c.At(z::adds), mid, (12.f + 5.f * u) * S, 0.785f + elapsed * 0.004f, {late ? kDanger : kMirror, 0.95f, 0.2f + 0.5f * u});
                c.At(z::addsCore).Rect(mid, 4, 4, {0, 1, 1});
            }
            if (b.owner >= 0) Gather(c.At(z::adds), from, u, 26.f, elapsed * 0.003f, {col, 0.4f + 0.5f * u, 0.5f});
            continue;
        }
        const unsigned age = elapsed - b.fireAt, life = (std::max)(1u, b.endAt - b.fireAt);
        const float w = StrikeWidth(age, life);
        const float heat = age < 90 ? 1.f - age / 90.f : 0.f;
        const float thick = b.radius * 1.15f;
        if (via) {
            c.At(z::halo).Line(from, mid, 16.f * w, {kDanger, 0.22f});
            c.At(z::beam).Line(from, mid, 7.f * w, {kDanger, 0.85f, 0.2f + 0.6f * heat});
            c.At(z::core).Line(from, mid, 2.5f * w, {0, 1, 1});
            Flash(c.At(z::adds), mid, 15.f * w, {kMirror, 1, 0.8f});
            Diamond(c.At(z::addsCore), mid, 12.f * S, 0.785f + elapsed * 0.004f, {0, 1, 1});
        }
        c.At(z::halo).Line(mid, end, thick * (1.45f + 0.3f * heat), {kDanger, 0.12f + 0.1f * heat});
        c.At(z::beam).Line(mid, end, thick * w, {kDanger, 0.75f, 0.15f + 0.75f * heat});
        c.At(z::core).Line(mid, end, 5.f * w, {0, 1, 1});
        c.At(z::backing).Rect(end, b.radius * 2.4f * (0.8f + 0.2f * w), 6.f + 5.f * w, {kDanger, 0.95f, 0.65f});
        Flash(c.At(z::hull), {end.x, end.y - 6}, b.radius * (0.7f + 0.5f * heat) * w, {kDanger, 1, 0.75f});
        if (b.owner >= 0) {
            // The muzzle is set into the hull: show the first stretch over the armour.
            const Point to = via ? mid : end;
            const float d = (std::max)(1.f, std::hypot(to.x - from.x, to.y - from.y));
            const Point out{from.x + (to.x - from.x) * 34.f / d, from.y + (to.y - from.y) * 34.f / d};
            c.At(z::face - z::under).Line(from, out, (via ? 7.f : thick) * w, {kDanger, 0.9f, 0.3f + 0.6f * heat});
            c.At(z::face).Line(from, out, 2.5f * w, {0, 1, 1});
        }
        if (age < 100) Flash(c.At(z::adds), from, 11.f * S * (1.f - age / 100.f), {kDanger, 1, 0.9f});
    }
}

// Hull points with a tilt and a squash about the hull centre.
struct HullPose {
    Point o;
    float c = 1, s = 0, kx = 1, ky = 1;
    Point operator()(float x, float y) const {
        x *= kx;
        y *= ky;
        return {o.x + x * c - y * s, o.y + x * s + y * c};
    }
};

// The perpendicular of a direction that faces up the screen: where a barrel catches the light.
inline Point TopSide(Point u) { return u.x < 0 ? Point{-u.y, u.x} : Point{u.y, -u.x}; }

// Armour in the spider's style, all from the box pool: a dark fill, an outline lit from above
// (faces turned up catch the light), thin highlights and three-square rivets. Points are hull
// coordinates in pixels. Every layer takes its own depth: equal keys of different shades flicker.
struct Plate {
    Canvas c;
    HullPose P;
    float Angle() const { return std::atan2(P.s, P.c); }
    // A segment between screen points, stretched by half its weight so corners close. From the
    // box pool, or the beam pool where `beam` says so (bosses share both with every shot).
    void Seg(float depth, Point a, Point b, float w, Ink ink, bool beam = false) const {
        const float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
        if (len < 0.3f) return;
        if (beam) {
            const float e = w * 0.5f / len;
            c.At(depth).Line({a.x - dx * e, a.y - dy * e}, {b.x + dx * e, b.y + dy * e}, w, ink);
        } else {
            c.At(depth).Turned(Mix(a, b, 0.5f), len + w, w, std::atan2(dy, dx), ink);
        }
    }
    void Edge(float depth, Point a, Point b, float w, Ink ink, bool beam = false) const { Seg(depth, P(a.x, a.y), P(b.x, b.y), w, ink, beam); }
    void Box(float depth, Point p, float w, float h, Ink ink) const {
        c.At(depth).Turned(P(p.x, p.y), w * P.kx, h * P.ky, Angle(), ink);
    }
    void Rivet(float depth, Point p, float s = 1) const {
        Box(depth, p, 7 * s, 7 * s, {0, 1, 0.28f});
        Box(depth + 1 / 64.f, p, 4.2f * s, 4.2f * s, {0, 1, -0.84f});
        Box(depth + 2 / 64.f, p, 2 * s, 2 * s, {0, 1, 0.66f});
    }
    // Stacked boxes inside a convex outline (inner extents of each band).
    template<std::size_t N>
    void Fill(float depth, const std::array<Point, N>& poly, int rows, Ink ink) const {
        float y0 = 1e9f, y1 = -1e9f;
        for (const auto& p : poly) y0 = (std::min)(y0, p.y), y1 = (std::max)(y1, p.y);
        const auto span = [&](float y, float& lo, float& hi) {
            lo = 1e9f, hi = -1e9f;
            for (std::size_t k = 0; k < N; ++k) {
                const Point a = poly[k], b = poly[(k + 1) % N];
                if ((a.y > y) == (b.y > y) && a.y != y) continue;
                const float x = a.y == b.y ? a.x : a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
                lo = (std::min)(lo, x), hi = (std::max)(hi, x);
                if (a.y == b.y) lo = (std::min)(lo, b.x), hi = (std::max)(hi, b.x);
            }
        };
        const float h = (y1 - y0) / rows;
        for (int r = 0; r < rows; ++r) {
            const float ya = y0 + r * h + 0.01f, yb = y0 + (r + 1) * h - 0.01f;
            float a0, a1, b0, b1;
            span(ya, a0, a1);
            span(yb, b0, b1);
            const float lo = (std::max)(a0, b0), hi = (std::min)(a1, b1);
            if (hi > lo) Box(depth, {(lo + hi) * 0.5f, (ya + yb) * 0.5f}, hi - lo + 1.5f, h + 0.6f, ink);
        }
    }
    // Outline lit from above. Each edge gets its own tiny depth step so corners never swap.
    template<std::size_t N>
    void Hull(float depth, const std::array<Point, N>& poly, float w, float light, float flash = 0, bool beam = false) const {
        Point m{0, 0};
        for (const auto& p : poly) m.x += p.x / N, m.y += p.y / N;
        for (std::size_t k = 0; k < N; ++k) {
            const Point a = poly[k], b = poly[(k + 1) % N];
            const float dx = b.x - a.x, dy = b.y - a.y, len = (std::max)(0.01f, std::hypot(dx, dy));
            float ny = dx / len;
            if (-dy / len * ((a.x + b.x) * 0.5f - m.x) + ny * ((a.y + b.y) * 0.5f - m.y) < 0) ny = -ny;
            Edge(depth + k / 1024.f, a, b, w, {0, 1, (std::max)(light - 0.32f * ny, flash)}, beam);
        }
    }
};

template<class Text>
void DrawSentry(Canvas cv, const Game& g, unsigned elapsed, Text text)
{
    constexpr float S = kScale;
    const auto& st = g.sentry;
    const auto& core = g.enemies[0];
    const float x = core.x, y = core.y;
    const float t = static_cast<float>(elapsed) * 0.001f;
    const bool stun = st.stunned(elapsed);
    const bool angry = g.hull * 2 <= g.maxHull;
    const float flash = elapsed < g.flashUntil ? 1.f : 0.1f;
    const float blink = elapsed % 140 < 70 ? 0.9f : 0.35f;
    const float hullFlash = stun ? (elapsed % 160 < 80 ? 0.45f : 0.05f) : flash;
    const bool shield = st.active && st.move == SentryMove::Shield;
    const bool mortar = st.active && st.move == SentryMove::Mortar;

    if (stun) text(605, 19, "STUNNED", 1);
    else if (st.active) text(605, 19, st.move == SentryMove::PrismCross ? "PRISM" : st.move == SentryMove::Ricochet ? "RICOCHET" : mortar ? "MORTAR" : "SHIELD", 1);
    else if (st.burstLeft > 0) text(605, 19, "TRACK", 1);

    // 1. Ricochet guides: dashed paths, the plate they will strike and the floor mark.
    const auto dashed = [&](Canvas c, Point a, Point b, int dashes, float w, Ink ink) {
        for (int k = 0; k < dashes; ++k) {
            const float u0 = static_cast<float>(k) / dashes, u1 = (k + 0.55f) / dashes;
            c.Line(Mix(a, b, u0), Mix(a, b, u1), w, ink);
        }
    };
    for (const auto& gd : st.guides) {
        if (!gd.on) continue;
        const float a = gd.fired ? 0.28f : blink;
        const unsigned col = gd.fired ? kMirror : kGold;
        const Point w{gd.wallX, gd.wallY};
        dashed(cv.At(z::zone - z::under), {gd.fromX, gd.fromY}, w, 7, 2.f, {col, a, 0.25f});
        dashed(cv.At(z::zone - z::under), w, {gd.targetX, kDeck}, 9, 2.2f, {col, a, 0.25f});
        const float wake = gd.fired ? 0.f : Progress(elapsed - (gd.fireAt > 600 ? gd.fireAt - 600 : 0), 600);
        cv.At(z::halo).Rect(w, 7.f, 24.f + 16.f * wake, {kGold, a, 0.7f});
        cv.At(z::halo).Rect({gd.targetX, kDeck + 22}, 26.f, 4.f, {col, a, 0.6f});
    }
    // A bouncing round flashes on the bulkhead just before it glances off.
    for (const auto& s : g.hostile) {
        if (!s.on || !s.bouncer) continue;
        const float gap = (std::min)(s.x - kBounceWall, kWidth - kBounceWall - s.x);
        if (gap < 26.f) Flash(cv.At(z::adds), {s.x < kWidth / 2 ? kBounceWall : kWidth - kBounceWall, s.y}, 16.f * (1.f - gap / 26.f) + 4.f, {kGold, 1, 0.7f});
    }

    // 2. Mortar shells: lobbed from the hull tubes, they drop in from above the HUD, stretch as
    //    they fall, and the brackets on the floor close onto the blast width.
    for (int i = 0; i < static_cast<int>(st.shells.size()); ++i) {
        const auto& sh = st.shells[i];
        const float lo = (std::max)(0.f, sh.x - kMortarRadius), hi = (std::min)(kWidth, sh.x + kMortarRadius);
        const float mx = (lo + hi) * 0.5f;
        if (!sh.alive) {
            // Scorch and smoke where a shell burst; nothing that looks dangerous.
            if (!sh.exploded || elapsed < sh.burstAt) continue;
            const unsigned age = elapsed - sh.burstAt;
            if (age >= 700) continue;
            const float fade = 1.f - age / 700.f;
            cv.At(z::zone).Rect({mx, kDeck + 24}, hi - lo, 5, {kDanger, 0.5f * fade, -0.45f});
            continue;
        }
        if (sh.exploded) {
            const unsigned age = elapsed - (sh.burstAt - 170u);
            const float u = Progress(age, 170);
            // A mushroom of fire: the faint halo is the exact lethal width, the column rises
            // and its cap swells (ease out), the pool on the floor burns white first.
            const float rise = EaseOut(u), width = hi - lo;
            const float top = kFloor - 30.f - 52.f * rise;
            cv.At(z::halo).Rect({mx, kFloor - 36}, width, 72, {kDanger, 0.2f - 0.08f * u, 0.2f});
            cv.At(z::beam).Rect({mx, (top + kFloor) * 0.5f}, width * (0.34f + 0.1f * rise), kFloor - top, {kGold, 0.9f - 0.3f * u, 0.45f});
            cv.At(z::beam + z::under).Rect({mx, top}, width * (0.55f + 0.4f * rise), 20.f + 8.f * rise, {kDanger, 0.9f - 0.35f * u, 0.35f});
            cv.At(z::core).Rect({mx, top - 2}, width * (0.3f + 0.25f * rise), 9.f, {kGold, 0.9f - 0.4f * u, 0.85f});
            cv.At(z::core + z::under).Rect({mx, kFloor - 4}, width, 9, {kGold, 1, 1.f - 0.5f * u});
            if (u < 0.45f) Flash(cv.At(z::adds), {sh.x, kFloor - 10}, kMortarRadius * (1.f - u), {0, 1, 1});
            Arc(cv.At(z::adds), {sh.x, kFloor}, kMortarRadius * (0.4f + 0.75f * rise), tau * 0.5f, tau * 0.5f, 6, 3.f, {kGold, 1.f - u, 0.6f});
            continue;
        }
        const bool urgent = sh.y > kDeck - 170.f;
        const unsigned zcol = urgent ? kDanger : kGold;
        const float closing = std::clamp((sh.y - (kHudY + 26.f)) / (kDeck - 10.f - kHudY - 26.f), 0.f, 1.f);
        cv.At(z::zone).Rect({mx, kDeck + 21}, hi - lo, 4.5f, {zcol, urgent ? blink : 0.55f, 0});
        const float hw = kMortarRadius * (1.f + 0.9f * (1.f - closing));
        for (float s : {-1.f, 1.f}) cv.At(z::zone).Rect({sh.x + s * hw, kDeck + 14}, 3, 13, {zcol, 0.4f + 0.5f * closing, 0.3f});
        dashed(cv.At(z::zone - z::under), {sh.x, sh.y + 22}, {sh.x, kDeck}, 6, 1.6f, {zcol, 0.32f, 0.25f});
        const bool falling = elapsed >= sh.warnAt;
        const unsigned fall = falling ? elapsed - sh.warnAt : 0;
        if (falling && fall < 180) {
            const float u = fall / 180.f;
            cv.At(z::adds - z::under).Line({sh.x, kHudY + 2}, {sh.x, sh.y - 12}, 6.f * (1.f - u) + 2.f, {zcol, 0.7f * (1.f - u), 0.6f});
        }
        const float stretch = falling ? 1.f + (std::min)(0.35f, sh.vy / 600.f) : 1.f;
        const float pop = falling ? Back(fall / 160.f) : 0.65f;
        const float sFlash = elapsed < sh.flashUntil ? 1.f : 0.25f;
        if (falling) Trail(cv.At(z::adds - z::under), {sh.x, sh.y - 14 * S}, {0, sh.vy}, 0.16f, 4.f, {zcol, 0.35f, 0.3f});
        const Canvas body = cv.At(z::adds);
        const float h = 16 * S * stretch * pop, wv = 14 * S * pop / stretch;
        for (float side : {-1.f, 1.f}) {
            body.Line({sh.x, sh.y - h}, {sh.x + side * wv, sh.y}, 4 * S, {zcol, 1, sFlash});
            body.Line({sh.x, sh.y + h}, {sh.x + side * wv, sh.y}, 4 * S, {zcol, 1, sFlash});
        }
        cv.At(z::addsCore).Rect({sh.x, sh.y}, 10 * S * pop, 10 * S * pop, {kDanger, 0.9f, sFlash});
        if (sh.maxHp > 1) {
            const float bw = 28 * S, frac = static_cast<float>(sh.hp) / sh.maxHp;
            cv.At(z::addsCore).Rect({sh.x, sh.y - 24 * S}, bw, 3 * S, {0, 0.28f, 0});
            cv.At(z::addsTop).Rect({sh.x - bw * 0.5f + bw * frac * 0.5f, sh.y - 24 * S}, bw * frac, 3 * S, {kMirror, 1, 0.7f});
        }
    }

    // 3. Stagger Shield: power is drawn up from the floor into the emitter, then the column
    //    fires fat and white, settles and thins. The faint halo always shows the full width.
    float squash = 0.f;
    if (shield) {
        const float rad = st.shieldBeamRadius();
        const float lo = (std::max)(0.f, x - rad), hi = (std::min)(kWidth, x + rad);
        const float fromY = y + 42 * S;
        const float colY = (fromY + kFloor) * 0.5f, colH = kFloor - fromY;
        if (st.beamFired) {
            const unsigned age = elapsed - st.beamFireAt, life = (std::max)(1u, st.beamEndAt - st.beamFireAt);
            const float w = StrikeWidth(age, life);
            const float heat = age < 90 ? 1.f - age / 90.f : 0.f;
            const float pulse = 0.5f + 0.5f * std::sin(t * 53);
            squash = (std::max)(squash, 1.f - EaseOut(Progress(age, 220)));
            cv.At(z::halo).Rect({(lo + hi) * 0.5f, colY}, hi - lo, colH, {kDanger, 0.17f + 0.08f * pulse + 0.15f * heat, 0});
            for (float edge : {lo + 1.5f, hi - 1.5f}) cv.At(z::beam).Rect({edge, colY}, 3.f, colH, {kDanger, 0.9f, 0.4f});
            cv.At(z::beam + z::under).Rect({(lo + hi) * 0.5f, colY}, (hi - lo) * 0.4f * w, colH, {kGold, 0.8f, 0.4f + 0.6f * heat});
            cv.At(z::core).Rect({(lo + hi) * 0.5f, colY}, (10.f + 5.f * pulse) * w, colH, {0, 1, 1});
            cv.At(z::backing).Rect({(lo + hi) * 0.5f, kFloor - 2}, (hi - lo) * (0.9f + 0.15f * w), 10.f + 6.f * w, {kDanger, 1, 0.8f});
            Flash(cv.At(z::hull), {x, kFloor - 8}, 40.f * w, {kGold, 1, 0.8f});
            Flash(cv.At(z::adds), {x, fromY}, 22.f * w, {0, 1, 1});
        } else {
            const float chargeU = st.beamFireAt > st.beamStart ? Progress(elapsed - st.beamStart, st.beamFireAt - st.beamStart) : 1.f;
            const unsigned bCol = chargeU > 0.72f ? kDanger : kGold;
            cv.At(z::zone).Rect({(lo + hi) * 0.5f, colY}, hi - lo, colH, {bCol, 0.06f + 0.08f * chargeU, 0});
            cv.At(z::zone).Rect({(lo + hi) * 0.5f, kDeck + 20}, hi - lo, 5.f, {bCol, blink, 0});
            for (float side : {-1.f, 1.f})
                cv.At(z::zone - z::under).Line({x + side * 26 * S, fromY}, {std::clamp(x + side * rad, 0.f, kWidth), kDeck}, 2.2f, {bCol, blink});
            const Canvas up = cv.At(z::halo);
            if (up.Fits(0, 6)) for (int k = 0; k < 6; ++k) {
                const float side = k % 2 ? 1.f : -1.f;
                const float ph = static_cast<float>((elapsed + k * 170u) % 520u) / 520.f;
                const Point a{x + side * rad * (0.45f + 0.15f * (k / 2)), kFloor}, b{x, fromY};
                up.Line(Mix(a, b, ph * ph), Mix(a, b, (std::min)(1.f, ph * ph + 0.09f)), 2.5f, {bCol, (0.15f + 0.75f * chargeU) * (1.f - ph * 0.5f), 0.45f});
            }
            Flash(cv.At(z::adds), {x, fromY}, 6.f + 14.f * chargeU, {bCol, 0.5f + 0.5f * chargeU, 0.7f});
            // Last instant before the discharge: a pilot thread finds the floor.
            if (chargeU > 0.85f) cv.At(z::beam).Rect({x, colY}, 2.f + 10.f * (chargeU - 0.85f), colH, {0, (chargeU - 0.85f) * 6.f, 1});
        }
    }

    // 4. Pose: tilt and wobble when stunned, squash on every heavy shot (squash and stretch).
    for (const auto& b : g.beams)
        if (b.on && b.owner == 0 && elapsed >= b.fireAt) squash = (std::max)(squash, 0.7f * (1.f - EaseOut(Progress(elapsed - b.fireAt, 180))));
    for (int i = 0; i < 4 && mortar; ++i) {
        const unsigned at = st.moveAt + 140u * i;
        if (elapsed >= at && elapsed - at < 160) squash = (std::max)(squash, 0.5f * (1.f - Progress(elapsed - at, 160)));
    }
    float tilt = 0.f;
    if (stun) {
        const unsigned age = elapsed + 1450u - st.stunUntil;
        tilt = 0.16f * std::sin(age * 0.011f) * (0.45f + 0.55f * std::exp(-static_cast<float>(age) * 0.0016f));
    }
    const HullPose P{{x, y}, std::cos(tilt), std::sin(tilt), 1.f + 0.07f * squash, 1.f - 0.1f * squash};

    // 5. Struts from the hood tips while braced: they shoot out past their stop and settle.
    const auto D = [](float k) { return z::backing + k / 32.f; }; // the hull's own depth ladder
    const float rimFlash = hullFlash > 0.3f ? hullFlash : -1.f;
    if (st.braced) {
        const unsigned age = elapsed - st.braceAt;
        const float u = Back(Progress(age, 260));
        const Canvas strut = cv.At(z::backing - 1 / 32.f);
        for (float side : {-1.f, 1.f}) {
            const Point foot{x + side * (70.f + 16.f * u), y + 18};
            strut.Line(P(side * 58, -28), foot, 4.f, {kGold, 0.9f, (std::max)(0.f, rimFlash)});
            strut.At(z::backing - 1 / 64.f).Rect(foot, 9, 18, {kGold, 0.95f, 0.35f});
            if (age >= 180 && age < 320) Flash(cv.At(z::face), foot, 14.f * (1.f - (age - 180) / 140.f), {kGold, 1, 0.8f});
        }
    }

    // 6. Hull: collars, a head that holds the eye, and the heavy hood whose brow slopes onto
    //    the eye from both sides. It fills the 128 x 82 hit box; only the guns reach past it.
    const Plate pl{cv, P};
    constexpr std::array<Point, 8> hood{{{-52, -42}, {52, -42}, {64, -32}, {64, -26}, {24, -10}, {-24, -10}, {-64, -26}, {-64, -32}}};
    constexpr std::array<Point, 6> head{{{-33, -14}, {33, -14}, {33, 18}, {25, 26}, {-25, 26}, {-33, 18}}};
    constexpr std::array<Point, 4> collar{{{-34, 26}, {34, 26}, {29, 32}, {-29, 32}}};
    constexpr std::array<Point, 4> neck{{{-22, 32}, {22, 32}, {17, 38}, {-17, 38}}};
    const Ink dim{0, 1, -0.42f};
    pl.Fill(D(6), collar, 2, {0, 1, -0.66f});
    pl.Fill(D(6), neck, 2, {0, 1, -0.66f});
    pl.Hull(D(7), collar, 2.5f, -0.12f, rimFlash, true);
    pl.Hull(D(7) + 8 / 1024.f, neck, 2.5f, -0.12f, rimFlash, true);
    pl.Edge(D(7.5f), {-30, 27.6f}, {30, 27.6f}, 1.2f, {0, 1, 0.5f});
    for (float k : {-8.f, 0.f, 8.f}) pl.Edge(D(7.5f), {k, 33.5f}, {k, 36.5f}, 2, dim);
    pl.Fill(D(8), head, 4, {0, 1, -0.78f});
    pl.Hull(D(9), head, 3, -0.12f, rimFlash, true);
    for (float side : {-1.f, 1.f}) pl.Edge(D(10), {side * 30, -6}, {side * 30, 14}, 1.5f, dim);

    // Mortar tubes on the roof; each kicks down as it lobs a shell.
    for (float side : {-1.f, 1.f}) {
        float drop = 0.f;
        for (int i = 0; i < 4 && mortar; ++i) {
            if ((i % 2 ? 1.f : -1.f) != side) continue;
            const unsigned at = st.moveAt + 140u * i;
            if (elapsed >= at && elapsed - at < 200) drop = (std::max)(drop, 5.f * (1.f - EaseOut(Progress(elapsed - at, 200))));
        }
        pl.Edge(D(9), {side * 22, -40 + drop}, {side * 22, -51 + drop}, 9, {0, 1, -0.7f});
        pl.Edge(D(9.5f), {side * 22, -40 + drop}, {side * 22, -51 + drop}, 4.5f, {0, 1, drop > 0 ? 0.7f : -0.1f});
        pl.Box(D(10), {side * 22, -52 + drop}, 11, 2.5f, {0, 1, 0.3f});
        if (drop > 2.f) Flash(cv.At(z::face), P(side * 22, -58), 10.f + drop * 2.f, {kGold, 1, 0.8f});
    }

    pl.Fill(D(11), hood, 6, {0, 1, -0.66f});
    pl.Hull(D(12), hood, 3, -0.08f, rimFlash, true);
    pl.Edge(D(13), {-48, -38.5f}, {48, -38.5f}, 1.2f, {0, 1, 0.3f});
    pl.Edge(D(13), {0, -38}, {0, -20}, 1.5f, dim);
    for (float side : {-1.f, 1.f}) {
        pl.Edge(D(13), {side * 60, -29}, {side * 27, -15.5f}, 1.2f, {0, 1, 0.22f});
        pl.Edge(D(13), {side * 40, -36}, {side * 16, -36}, 1.5f, dim);
        for (int k = 0; k < 3; ++k) pl.Edge(D(13), {side * (32.f + k * 7), -32}, {side * (35.f + k * 7), -27}, 1.6f, dim);
        pl.Rivet(D(14), {side * 50, -35});
    }
    cv.At(D(14)).Turned(P(0, -28), 6, 6, pl.Angle() + 0.785f, {0, 1, -0.2f});

    // Scanner on the left hood tip: turns all the time, stops and droops when stunned.
    const float spin = stun ? 0.4f : t * 2.6f;
    const float bar = 3.f + 9.f * std::fabs(std::cos(spin));
    pl.Edge(D(13), {-58, -37}, {-58, -46}, 2, {0, 1, 0.05f});
    pl.Edge(D(13.5f), {-58 - bar, stun ? -46.f : -48.f}, {-58 + bar, -48}, 2.5f, {0, 1, 0.3f});
    pl.Box(D(14), {-58, -48}, 3, 3, {0, 1, 0.8f});
    pl.Box(D(14), {-58, -52}, 2, 2, {0, stun ? 0.2f : 0.35f + 0.65f * Pulse(elapsed, 900), 0.5f});

    // 7. The eye. It never turns red: it squints to aim, opens wide on the shot, and a red dot
    //    blinks in it while an attack winds up. Looking up means mortars.
    float open = angry ? 0.38f + 0.04f * std::sin(t * 6) : 0.6f + 0.06f * std::sin(t * 1.3f);
    float glare = angry ? 0.15f + 0.15f * std::sin(t * 8) : 0.f, dot = 0.f, lift = 0.f;
    float look = std::clamp((g.ship - x) * 0.006f, -1.f, 1.f);
    const float fastDot = elapsed % 170 < 85 ? 1.f : 0.25f;
    const unsigned since = st.lastShot ? elapsed - st.lastShot : 100000u;
    if (!st.active && st.burstLeft > 0) open = (std::min)(open, 0.42f), dot = fastDot;
    if (since < 140) open = 0.85f, glare = (std::max)(glare, 1.f - since / 140.f), dot = 0.f;
    for (const auto& b : g.beams) {
        if (!b.on || b.owner != 0) continue;
        if (elapsed < b.fireAt) {
            open = (std::min)(open, 0.55f - 0.41f * Smooth(Progress(elapsed - b.start, b.fireAt - b.start)));
            dot = fastDot;
        } else {
            const float u = Progress(elapsed - b.fireAt, 260);
            open = 1.05f - 0.25f * u, glare = (std::max)(glare, 1.f - u), dot = 0.f;
        }
    }
    for (const auto& gd : st.guides) {
        if (!gd.on) continue;
        if (!gd.fired) open = (std::min)(open, 0.45f), dot = fastDot, look = gd.wallX < x ? -1.f : 1.f;
        else if (elapsed - gd.fireAt < 200) glare = (std::max)(glare, 1.f - (elapsed - gd.fireAt) / 200.f);
    }
    if (mortar && elapsed - st.moveAt < 700) open = 0.9f, lift = 1.f, dot = 0.f;
    if (shield) {
        if (!st.beamFired) {
            const float u = st.beamFireAt > st.beamStart ? Progress(elapsed - st.beamStart, st.beamFireAt - st.beamStart) : 1.f;
            open = (std::min)(open, 0.5f - 0.38f * u), dot = fastDot;
        } else {
            const float u = Progress(elapsed - st.beamFireAt, 260);
            open = 1.05f - 0.25f * u, glare = (std::max)(glare, 1.f - u), dot = 0.f;
        }
    }
    if (stun) open = 0.3f + 0.12f * std::sin(t * 9), look = 0.7f * std::sin(t * 5.3f), dot = 0.f, glare = 0.f;
    else if (elapsed % 3400 < 110 && dot == 0.f && glare < 0.3f) open = 0.08f;
    if (elapsed < g.flashUntil) glare = 1.f;

    constexpr float W = 40, H = 24, ey = 4;
    pl.Box(D(18), {0, ey}, W + 9, H + 9, {0, 1, -0.88f});
    for (float e : {-1.f, 1.f}) pl.Box(D(19), {0, ey + e * (H + 5) * 0.5f}, W + 5, 1.2f, {0, 1, e < 0 ? -0.3f : 0.15f});
    pl.Box(D(20), {0, ey}, W, H, {0, 1, -0.95f});
    const float h = (std::max)(1.5f, H * (std::min)(1.f, open)), lid = (H - h) * 0.5f;
    pl.Box(D(21), {0, ey}, W - 2, h, {0, 1, -0.72f});
    pl.Box(D(22), {0, ey - h * 0.5f + std::fmod(elapsed / 9.f, (std::max)(1.f, h))}, W - 4, 1.2f, {0, 0.35f, 0.1f});
    const float ps = std::clamp(h - 1.5f, 2.5f, W * 0.36f), lim = (W - ps) * 0.5f - 1.5f;
    const float jx = stun ? static_cast<float>(static_cast<int>(elapsed / 70 % 3) - 1) * 3.f : 0.f;
    const Point pp{std::clamp(look * lim + jx, -lim, lim), ey - lift * (std::max)(0.f, (h - ps) * 0.5f - 0.5f)};
    const float pv = (std::min)(ps, h - 1);
    pl.Box(D(22.5f), pp, ps + 5, (std::min)(ps + 3, h), {0, 0.3f, 0.2f});
    pl.Box(D(23), pp, ps, pv, {0, stun && elapsed % 180 < 60 ? 0.35f : 1.f, 0.38f + 0.55f * glare});
    if (stun) pl.Box(D(23.5f), {pp.x - ps * 0.9f, pp.y + 1}, ps * 0.45f, (std::min)(ps * 0.45f, h - 1), {0, 0.5f, 0.3f});
    if (dot > 0) pl.Box(D(24), pp, (std::max)(3.f, ps * 0.4f), (std::max)(2.5f, (std::min)(ps * 0.4f, h - 1)), {kDanger, dot, 0.12f});
    else pl.Box(D(24), pp, ps * 0.42f, (std::min)(ps * 0.42f, h - 1), {0, 1, 0.95f});
    if (lid > 0.4f) {
        pl.Box(D(25), {0, ey - H * 0.5f + lid * 0.5f}, W, lid, {0, 1, -0.5f});
        pl.Box(D(25), {0, ey + H * 0.5f - lid * 0.5f}, W, lid, {0, 1, -0.6f});
    }
    const float cant = stun ? 2.5f * std::sin(t * 7) : 0.f;
    pl.Edge(D(26), {-W / 2, ey - h / 2 - cant}, {W / 2, ey - h / 2 + cant}, 1.5f, {0, 1, 0.5f});
    pl.Edge(D(26.5f), {-W / 2, ey + h / 2}, {W / 2, ey + h / 2}, 1.2f, {0, 1, -0.1f});
    for (float e : {-1.f, 1.f})
        pl.Edge(D(27), {-W / 2 + 2, ey + e * (h / 2 + 2)}, {W / 2 - 2, ey + e * (h / 2 + 2)}, 4, {0, 0.14f + 0.2f * glare, 0.4f});

    // 8. Side cannons hang under the hood wings and swing toward their shot. Prism lasers and
    //    bank shots leave the muzzle (SentryMuzzle), which gathers light before it fires.
    for (float side : {-1.f, 1.f}) {
        const Point shoulder = P(side * kSentryShoulderX, kSentryShoulderY);
        const float rest = kSentryRestAim + 0.04f * std::sin(t * 1.7f + side);
        Point muzzle{shoulder.x + side * std::sin(rest) * kSentryBarrel, shoulder.y + std::cos(rest) * kSentryBarrel};
        float charge = 0.f, kick = 0.f;
        bool hot = false;
        for (const auto& b : g.beams) {
            if (!b.on || b.owner != 0 || (b.offX < 0) != (side < 0)) continue;
            muzzle = Mix(muzzle, {b.fromX, b.fromY}, Back(Progress(elapsed - b.start, 180)));
            if (elapsed < b.fireAt) charge = (std::max)(charge, Progress(elapsed - b.start, b.fireAt - b.start));
            else hot = true, kick = (std::max)(kick, 1.f - EaseOut(Progress(elapsed - b.fireAt, 160)));
        }
        for (const auto& gd : st.guides) {
            if (!gd.on || (gd.fromX < x) != (side < 0)) continue;
            muzzle = {gd.fromX, gd.fromY};
            if (!gd.fired) charge = (std::max)(charge, elapsed + 600 >= gd.fireAt ? Progress(elapsed + 600 - gd.fireAt, 600) : 0.f);
            else kick = (std::max)(kick, 1.f - EaseOut(Progress(elapsed - gd.fireAt, 160)));
        }
        const float dx = muzzle.x - shoulder.x, dy = muzzle.y - shoulder.y, len = (std::max)(1.f, std::hypot(dx, dy));
        const Point u{dx / len, dy / len}, up = TopSide(u);
        const Point end{muzzle.x - u.x * 5.f * kick, muzzle.y - u.y * 5.f * kick};
        const float a = std::atan2(dy, dx);
        const Point breech = Mix(shoulder, end, 0.42f);
        pl.Seg(D(0), shoulder, breech, 12, {0, 1, -0.8f});
        pl.Seg(D(0), breech, end, 8, {0, 1, -0.8f});
        pl.Seg(D(1), shoulder, breech, 8, {0, 1, (std::max)(-0.3f, rimFlash)});
        pl.Seg(D(1), breech, end, 4, {0, 1, (std::max)(-0.16f, rimFlash)});
        pl.Seg(D(2), {shoulder.x + u.x * 3 + up.x * 2.6f, shoulder.y + u.y * 3 + up.y * 2.6f},
               {breech.x + up.x * 2.6f, breech.y + up.y * 2.6f}, 1.2f, {0, 1, 0.45f});
        for (float k : {0.74f, 0.9f}) cv.At(D(2)).Turned(Mix(shoulder, end, k), 2.2f, 8.5f, a, {0, 1, 0.12f});
        pl.Rivet(D(3), {side * kSentryShoulderX, kSentryShoulderY}, 1.2f);
        const unsigned col = hot || charge > 0.7f ? kDanger : charge > 0 ? kGold : 0u;
        const Point lensAt{end.x + u.x, end.y + u.y};
        if (col) {
            const float lens = 5.f + 4.f * charge;
            cv.At(z::pupil).Turned(lensAt, lens, lens, a, {col, 1, 0.2f + 0.5f * charge + (hot ? 0.4f : 0.f)});
            cv.At(z::pupil + z::under).Rect(lensAt, 2.6f, 2.6f, {0, 1, 1});
        } else {
            cv.At(D(2)).Turned(lensAt, 3, 5, a, {0, 1, -0.35f});
        }
    }

    // 9. Main gun under the head: tracks the ship and recoils on every round.
    if (!stun && !shield) {
        const Point pivot = P(0, 36);
        const float dx = st.turretAim - pivot.x, dy = kDeck - pivot.y;
        const float len = (std::max)(1.f, std::hypot(dx, dy));
        const Point u{dx / len, dy / len}, up = TopSide(u);
        const float recoil = since < 140 ? 8.f * (1.f - EaseOut(since / 140.f)) : 0.f;
        const float reach = 31.f - recoil, a = std::atan2(dy, dx);
        const Point tip{pivot.x + u.x * reach, pivot.y + u.y * reach};
        const bool aiming = !st.active && st.burstLeft > 0;
        if (aiming) {
            dashed(cv.At(z::zone - z::under), tip, {st.turretAim, kDeck}, 9, 1.8f, {kGold, blink * 0.75f, 0.25f});
            cv.At(z::zone).Rect({st.turretAim, kDeck + 22}, 22.f, 3.5f, {kGold, blink * 0.85f, 0.5f});
        }
        pl.Seg(D(16), pivot, tip, 10, {0, 1, -0.82f});
        pl.Seg(D(17), pivot, tip, 6, {0, 1, aiming ? -0.02f : (std::max)(-0.2f, rimFlash)});
        pl.Seg(D(18), {pivot.x + u.x * 4 + up.x * 1.6f, pivot.y + u.y * 4 + up.y * 1.6f},
               {tip.x - u.x * 3 + up.x * 1.6f, tip.y - u.y * 3 + up.y * 1.6f}, 1.5f, {0, 1, 0.62f});
        cv.At(D(18.5f)).Turned(Mix(pivot, tip, 0.5f), 3, 10, a, {0, 1, 0.25f});
        cv.At(D(19)).Turned(tip, 4, 11, a, {aiming ? kGold : 0u, 1, aiming ? 0.7f : 0.15f});
        pl.Box(D(20), {0, 36}, 14, 9, {0, 1, -0.35f});
        for (float e : {-1.f, 1.f}) {
            pl.Box(D(21), {0, 36 + e * 4.5f}, 15.4f, 1.4f, {0, 1, 0.1f});
            pl.Box(D(21), {e * 7, 36}, 1.4f, 7.6f, {0, 1, 0.1f});
        }
        pl.Rivet(D(22), {0, 36}, 0.8f);
        if (since < 70) Flash(cv.At(z::pupil + z::under), {tip.x + u.x * 6, tip.y + u.y * 6}, 12.f * (1.f - since / 70.f), {kGold, 1, 0.9f});
    }

    // 10. Shield dome: one plate per hit it can take; the middle plates hold out longest.
    if (shield && !st.beamFired && st.shieldHp > 0) {
        const int n = (std::max)(1, st.shieldMax);
        const float sFlash = elapsed < st.shieldFlashUntil ? 1.f : 0.25f;
        const float frac = static_cast<float>(st.shieldHp) / n;
        const unsigned col = frac <= 0.35f ? kGold : kMirror;
        const Point c0{x, y + 16 * S};
        const float rx = 66 * S, ry = 27 * S, a0 = 0.1f * 3.141593f, a1 = 0.9f * 3.141593f;
        const auto at = [&](float a) { return Point{c0.x - std::cos(a) * rx, c0.y + std::sin(a) * ry}; };
        const Canvas dome = cv.At(z::face), glow = cv.At(z::halo);
        for (int k = 0; k < n; ++k) {
            const float centre = std::fabs(k - (n - 1) * 0.5f);
            int rank = 0;
            for (int j = 0; j < n; ++j) if (std::fabs(j - (n - 1) * 0.5f) < centre || (std::fabs(j - (n - 1) * 0.5f) == centre && j < k)) ++rank;
            const bool alive = rank < st.shieldHp;
            const float s0 = a0 + (a1 - a0) * (k + 0.06f) / n, s1 = a0 + (a1 - a0) * (k + 0.94f) / n;
            if (alive) {
                glow.Line(at(s0), at(s1), 15.f * S, {col, 0.16f + 0.2f * (sFlash > 0.5f)});
                dome.Line(at(s0), at(s1), 6.f * S, {col, 0.95f, sFlash});
            } else {
                dome.Line(at(s0), Mix(at(s0), at(s1), 0.35f), 2.f, {col, 0.25f});
            }
        }
        for (float side : {-1.f, 1.f}) cv.At(z::pupil).Rect({x + side * 65 * S, y + 32 * S}, 5 * S, 24 * S, {col, 0.95f, sFlash});
    }

    // 11. Stunned: crackle across the hull.
    if (stun && elapsed % 260 < 90) {
        const unsigned seed = elapsed / 48;
        Bolt(cv.At(z::pupil), P(-44 * S, -12 * S), P(36 * S, 14 * S), 4, 7.f, 2.2f, kMirror, seed, 0.9f, 1, false);
    }
    if (elapsed < g.flashUntil) Flash(cv.At(z::pupil + z::under), {x, y}, 46, {0, Progress(g.flashUntil - elapsed, 65), 1});
}

// SENTRY's room: armoured bulkheads (the ricochet walls), a radar scope, a fire-control
// readout and a range ruler. All of it reacts to the move in progress.
inline void SentryFx(Canvas c, const Game& g, unsigned elapsed)
{
    const auto& st = g.sentry;
    const auto& core = g.enemies[0];
    const unsigned age = elapsed - g.waveAt;
    const bool stun = st.stunned(elapsed);
    const bool angry = g.hull * 2 <= g.maxHull;
    unsigned accent = angry ? kDanger : kMirror;
    if (st.active && st.move == SentryMove::PrismCross) accent = kDanger;
    if (st.active && st.move == SentryMove::Mortar) accent = kGold;
    if (stun) accent = kGold;
    const Canvas deep = c.At(.625f), bg = c.At(.75f);
    Gradient(deep, {kWidth / 2, kHudY + 90}, kWidth, 170, 6, {accent, .05f}, .004f);

    // Bulkheads with hazard chevrons; a strip lights where a ricochet is about to strike.
    for (float side : {-1.f, 1.f}) {
        const float wx = side < 0 ? kBounceWall * 0.5f : kWidth - kBounceWall * 0.5f;
        if (!bg.Fits(2, 8)) break;
        bg.Rect({wx, (kHudY + kDeck) * 0.5f + 8}, kBounceWall + 2, kDeck - kHudY - 14, {0, .11f});
        for (int i = 0; i < 8; ++i) {
            const float cy = kHudY + 40.f + i * 66.f;
            bg.Line({wx - side * 6.f, cy}, {wx + side * 6.f, cy + 12.f}, 2.2f, {kGold, .12f});
        }
    }
    for (const auto& gd : st.guides) {
        if (!gd.on || !bg.Fits(1, 0)) continue;
        const float wx = gd.wallX < kWidth / 2 ? kBounceWall * 0.5f : kWidth - kBounceWall * 0.5f;
        bg.Rect({wx, gd.wallY}, kBounceWall + 4, 70, {kGold, gd.fired ? .12f : .22f + .12f * Pulse(elapsed, 280), .3f});
    }

    // The turret hangs from the ceiling on a mast and two stays.
    if (bg.Fits(0, 3)) {
        bg.Line({core.x, kHudY + 5}, {core.x, core.y - 44}, 3, {0, .45f});
        for (float s : {-1.f, 1.f}) bg.Line({core.x + s * 96, kHudY + 5}, {core.x + s * 40, core.y - 42}, 2, {0, .28f});
    }

    // Radar scope, upper left: the sweep paints a blip on the ship as it passes.
    const Point o{96, 152};
    constexpr float R = 56;
    Ring(bg, o, R, 1.5f, {accent, .11f}, 14);
    Ring(bg, o, R * 0.52f, 1.2f, {0, .07f}, 10);
    if (bg.Fits(3, 3)) {
        bg.Rect(o, 2 * R, 1.2f, {0, .06f});
        bg.Rect(o, 1.2f, 2 * R, {0, .06f});
        const float sweep = stun ? 1.1f : age * 0.0026f;
        for (int k = 0; k < 3; ++k) {
            const float a = sweep - k * 0.13f;
            bg.Line(o, {o.x + std::cos(a) * R, o.y + std::sin(a) * R}, 2.f, {accent, .26f - .08f * k, .3f});
        }
        const Point blip{o.x + (g.ship - kWidth / 2) / kWidth * 2.f * R * 0.8f, o.y + R * 0.55f};
        float diff = std::fmod(sweep - std::atan2(blip.y - o.y, blip.x - o.x), tau);
        if (diff < 0) diff += tau;
        bg.Rect(blip, 5, 5, {kDanger, .15f + .6f * std::exp(-diff * 1.4f), .4f});
    }
    if (bg.Fits(0, 0, 1)) bg.TextBehind({o.x, o.y + R + 16}, stun ? "SCAN --" : "SCAN", {0, .1f});

    // Fire-control readout, upper right: bearing and range from the turret to the ship.
    const float dx = g.ship - core.x, dy = kDeck - core.y;
    const int az = static_cast<int>(std::lround(90.f - std::atan2(dy, dx) * 57.29578f + 360.f)) % 360;
    const int rng = static_cast<int>(std::hypot(dx, dy));
    char line1[16], line2[16], line3[24];
    std::snprintf(line1, sizeof line1, "AZ %03d", az);
    std::snprintf(line2, sizeof line2, "RNG %04d", rng);
    const char* state = stun ? "FAULT" : !st.active ? (st.burstLeft > 0 ? "LOCK" : "TRACK")
                      : st.move == SentryMove::PrismCross ? "PRISM"
                      : st.move == SentryMove::Ricochet ? "BANK"
                      : st.move == SentryMove::Mortar ? "INCOMING" : "SHIELD";
    if (st.active && st.move == SentryMove::Shield && !st.beamFired)
        std::snprintf(line3, sizeof line3, "SHIELD %d/%d", st.shieldHp, st.shieldMax);
    else std::snprintf(line3, sizeof line3, "%s", state);
    const float lock = st.burstLeft > 0 && !st.active ? (elapsed % 300 < 150 ? .3f : .12f) : .14f;
    if (bg.Fits(0, 0, 3)) {
        bg.TextBehind({852, 118}, line1, {0, .12f});
        bg.TextBehind({852, 146}, line2, {0, .12f});
        bg.TextBehind({852, 178}, line3, {accent, lock + .06f});
    }
    if (bg.Fits(0, 2)) {
        bg.Line({796, 100}, {796, 196}, 1.5f, {0, .08f});
        bg.Line({796, 196}, {900, 196}, 1.5f, {0, .08f});
    }

    // Stunned: smoke curls up off the hull roof.
    if (stun && c.Fits(0, 0, 4)) {
        for (int k = 0; k < 4; ++k) {
            const float u = static_cast<float>((elapsed + k * 230u) % 920u) / 920.f;
            const Point p{core.x + (k - 1.5f) * 18.f + 7.f * std::sin(u * 6.f + k), core.y - 40.f - 58.f * u};
            c.TextBehind(p, u < 0.35f ? "o" : u < 0.7f ? "*" : ".", {0, 0.6f * (1.f - u), -0.2f});
        }
    }

    // Range ruler under the deck.
    for (int i = 0; i < 20 && bg.Fits(1, 0); ++i) {
        const float rx = 23.f + i * 46.f;
        bg.Rect({rx, kDeck + 32}, i % 5 ? 1.5f : 2.5f, i % 5 ? 5.f : 9.f, {0, .1f});
    }
}

} // namespace art
} // namespace sector
