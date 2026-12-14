#pragma once
#include "SectorRasterArt.h"

// ARACHNID «Вдова»: a widow walking upside down on the ceiling. Six legs stand on the ceiling and
// step in tripods as the body travels; the body hangs under them inside the hit box. An hourglass
// on the abdomen counts down to the next move and flips when it starts (gold sand: under 0.6 s
// left). Eight lenses and no mouth. STRIKE: a leg leaves the ceiling, cocks gold and telescopes
// into the floor. Everything here reads the simulation and the clock; nothing advances gameplay.
namespace sector {
namespace art {

constexpr float kCeilY = 46.f;              // the ceiling the widow walks on
constexpr int kSlamLeg[5] = {0, 3, 1, 4, 2}; // which leg throws each strike (0-2 left, 3-5 right)

// Room for a decoration that still leaves every live shot, the ship and the HUD their pieces.
inline bool Room(Canvas c, const Game& g, std::size_t boxes, std::size_t beams)
{
    std::size_t keep = 18;
    for (const auto& s : g.hostile) keep += s.on;
    for (const auto& s : g.shots) keep += s.on;
    return c.Fits(boxes + keep, beams + 24);
}

struct WidowLeg {
    float side = 1;
    int pair = 0;
    Point hip{};
    float rest = 0, a = 0, b = 0, off = 0;
};

inline WidowLeg LegOf(int leg)
{
    constexpr float hx[] = {26, 32, 33}, hy[] = {11, 19, 28};
    constexpr float kx[] = {156, 112, 72}, ky[] = {-64, -28, 4};
    constexpr float fx[] = {174, 128, 84};
    WidowLeg w;
    w.side = leg < 3 ? -1.f : 1.f;
    w.pair = leg % 3;
    const int p = w.pair;
    w.hip = {w.side * hx[p], hy[p]};
    const Point knee{w.side * kx[p], ky[p]}, foot{w.side * fx[p], -108};
    w.rest = foot.x;
    w.a = std::hypot(knee.x - w.hip.x, knee.y - w.hip.y);
    w.b = std::hypot(foot.x - knee.x, foot.y - knee.y);
    w.off = ((p + (leg < 3 ? 0 : 1)) % 2) * .5f;
    return w;
}

// Two-bone reach: the knee bends outward on each side.
inline Point Knee(Point h, Point f, float a, float b, float bend)
{
    const float dx = f.x - h.x, dy = f.y - h.y;
    const float d = std::clamp(std::hypot(dx, dy), std::fabs(a - b) + 1, a + b - .5f);
    const float base = std::atan2(dy, dx);
    const float turn = std::acos(std::clamp((a * a + d * d - b * b) / (2 * a * d), -1.f, 1.f)) * bend;
    return {h.x + a * std::cos(base + turn), h.y + a * std::sin(base + turn)};
}

// Tripod gait from the body's x alone: a planted foot stays put on the ceiling as the body moves.
struct Stride { float x, lift; };
inline Stride Gait(float gx, const WidowLeg& w, bool angry)
{
    const float stride = angry ? 34.f : 46.f, reach = .72f * stride;
    float p = std::fmod(gx / stride + w.off, 1.f);
    if (p < 0) p += 1;
    if (p < .72f) return {w.rest + reach * .5f - p * stride, 0};
    const float u = (p - .72f) / .28f;
    return {w.rest - reach * .5f + reach * u, std::sin(u * 3.14159265f)};
}

// The hourglass: where the sand is and how far the glass has turned.
struct Glass {
    float angle = 0, top = 1, bottom = 0;
    bool flowing = true, gold = false;
};

inline Glass Hourglass(const Game& g, unsigned elapsed)
{
    Glass s;
    const bool started = g.specialAt && g.specialAt >= g.waveAt && elapsed >= g.specialAt;
    if (started && elapsed - g.specialAt < 320) {
        s.angle = 3.14159265f * Back(Progress(elapsed - g.specialAt, 320));
        s.top = 0;
        s.bottom = 1;
        s.flowing = false;
        return s;
    }
    const unsigned from = started ? g.specialAt + 320 : g.waveAt;
    const float u = g.nextSpecial > from ? Progress(elapsed - from, g.nextSpecial - from) : 1.f;
    s.top = 1 - u;
    s.bottom = u;
    s.gold = g.nextSpecial > elapsed && g.nextSpecial - elapsed < 600;
    return s;
}

// The next move is BROOD: the egg sockets on the abdomen fill gold over its last 1.5 s.
inline int EggsLoaded(const Game& g, unsigned elapsed)
{
    if (g.spider.cycle % 3 != 1 || g.nextSpecial <= elapsed) return 0;
    const unsigned left = g.nextSpecial - elapsed;
    return left >= 1500 ? 0 : (std::min)(4, static_cast<int>(4.f * (1.f - left / 1500.f)) + 1);
}

// One leg. The thigh and shin come from the beam pool; the strike shin ends exactly on the mark.
inline void DrawWidowLeg(Canvas cv, const Game& g, int leg, unsigned elapsed, float flash)
{
    const auto& core = g.enemies[0];
    const Point o{core.x, core.y};
    const bool angry = g.hull * 2 <= g.maxHull;
    const WidowLeg w = LegOf(leg);
    const Stride st = Gait(core.x, w, angry);
    const bool limp = angry && leg == 1 && elapsed % 900 < 160;
    const Point stand{st.x, kCeilY - o.y + 12 * st.lift + (limp ? 18.f : 0.f)};
    // Cocked: raised up and out, at a reach both bones can make so the knee stays put.
    const float reach = std::fabs(w.a - w.b) + .4f * (w.a + w.b - std::fabs(w.a - w.b));
    const Point cock{w.hip.x + w.side * .876f * reach, w.hip.y - .482f * reach};
    Point foot = stand;
    bool strike = false;
    float tele = 0, tipBack = -1;
    unsigned hue = 0;
    Point target{};
    for (int i = 0; i < 5; ++i) {
        const auto& sl = g.spider.slams[i];
        if (kSlamLeg[i] != leg || !sl.hitAt || elapsed < sl.warnAt || elapsed >= sl.endAt + 300) continue;
        if (!sl.on && elapsed < sl.endAt) continue;
        target = {sl.x - o.x, kDeck + 4 - o.y};
        if (elapsed < sl.hitAt) {
            const float u = Smooth(Progress(elapsed - sl.warnAt, sl.hitAt - sl.warnAt));
            foot = Mix(stand, cock, u);
            hue = kGold;
        } else if (elapsed < sl.endAt) {
            foot = cock;
            strike = true;
            tele = 1;
            hue = kDanger;
        } else {
            const float v = Smooth(Progress(elapsed - sl.endAt, 300));
            foot = Mix(cock, stand, v);
            tele = 1 - v;
            tipBack = v;
        }
        break;
    }
    const Point knee = Knee(w.hip, foot, w.a, w.b, w.side);
    Point tip = foot;
    if (strike) tip = target;
    else if (tipBack >= 0 && tipBack < .4f) tip = Mix(target, cock, tipBack / .4f);
    const auto at = [&](Point p) { return Point{o.x + p.x, o.y + p.y}; };
    const float l = (std::max)(std::array<float, 3>{-.12f, -.2f, -.28f}[w.pair], flash);
    const float under = z::backing - 1 / 64.f;
    // Thigh: dark outline, body, a lit ridge on the upper half.
    const auto bone = [&](Point a, Point b, float width, float light) {
        const float dx = b.x - a.x, dy = b.y - a.y, len = (std::max)(.01f, std::hypot(dx, dy)), e = (width + 4) * .5f / len;
        cv.At(under).Line({a.x - dx * e, a.y - dy * e}, {b.x + dx * e, b.y + dy * e}, width + 4, {hue, 1, -.86f});
        cv.At(z::backing).Line(a, b, width, {hue, 1, light});
    };
    bone(at(w.hip), at(knee), 5.6f, l);
    cv.At(z::backing + 1 / 64.f).Line(at(w.hip), at(Mix(w.hip, knee, .5f)), 1.7f, {hue, 1, l + .5f});
    bone(at(knee), at(tip), 4, l + .06f);
    if (tele > 0) for (float u : {.35f, .65f}) {
        const Point p = at(Mix(knee, tip, u));
        cv.At(z::backing + 2 / 64.f).Turned(p, 2.4f, 8, std::atan2(tip.y - knee.y, tip.x - knee.x), {hue, tele, .3f});
    }
    cv.At(z::backing + 2 / 64.f).Rect(at(knee), 6, 6, {0, 1, (std::max)(.28f, flash)});
    cv.At(z::backing + 3 / 64.f).Rect(at(knee), 3, 3, {0, 1, -.84f});
    const Point t = at(tip);
    if (!hue && tipBack < 0 && tip.y <= kCeilY - o.y + 1) {
        // A claw hooked onto the ceiling.
        cv.At(z::backing + 1 / 64.f).Line({t.x - 4, t.y + 3}, t, 1.6f, {0, 1, .3f});
        cv.At(z::backing + 1 / 64.f).Line(t, {t.x + 4, t.y + 3}, 1.6f, {0, 1, .3f});
    } else if (!strike) {
        const float a = std::atan2(tip.y - knee.y, tip.x - knee.x);
        cv.At(z::backing + 1 / 64.f).Line(t, {t.x + std::cos(a + .6f) * 6, t.y + std::sin(a + .6f) * 6}, 1.8f, {hue, 1, .4f});
    }
    if (limp || (angry && leg == 1 && elapsed % 900 < 260)) for (int k = 0; k < 3; ++k)
        cv.At(z::backing + 3 / 64.f).Rect(at({knee.x + (Hash(elapsed / 90, k) - .5f) * 10, knee.y + 4 + k * 4.f}), 1.6f, 1.6f, {kGold, .9f, .5f});
}

inline void DrawWidowBody(Canvas cv, const Game& g, unsigned elapsed)
{
    const auto& sp = g.spider;
    const auto& core = g.enemies[0];
    const float x = core.x, y = core.y;
    const bool angry = g.hull * 2 <= g.maxHull;
    const float flash = elapsed < g.flashUntil ? .95f : -1.f;
    const float t = elapsed * .001f;
    const auto D = [](int k) { return z::backing + 1 / 16.f + k / 64.f; };
    const Plate pl{cv, {{x, y}, 1, 0, 1, 1}};
    const auto lit = [&](float v) { return Ink{0, 1, (std::max)(v, flash)}; };
    const bool hot = std::any_of(sp.slams.begin(), sp.slams.end(), [&](const LegSlam& s) {
        return s.on && elapsed >= s.hitAt && elapsed < s.endAt;
    });
    const bool firing = sp.barrageUntil && elapsed < sp.barrageUntil && elapsed >= sp.webStart + 480;

    // Abdomen: a dark plate with two seams and side ridges, the hourglass in the middle.
    constexpr std::array<Point, 10> belly{{{-28, -42}, {28, -42}, {43, -34}, {49, -20}, {44, -6},
                                           {29, 3}, {-29, 3}, {-44, -6}, {-49, -20}, {-43, -34}}};
    pl.Fill(D(0), belly, 8, {0, 1, -.74f});
    pl.Hull(D(1), belly, 3, .06f, flash, true);
    pl.Box(D(2), {0, -34}, 74, 1.2f, {0, 1, -.38f});
    pl.Box(D(2), {0, -5}, 76, 1.2f, {0, 1, -.38f});
    const int eggs = EggsLoaded(g, elapsed);
    for (float s : {-1.f, 1.f}) {
        pl.Edge(D(2), {s * 33, -32}, {s * 38, -20}, 1.2f, {0, 1, -.3f});
        pl.Edge(D(2), {s * 38, -20}, {s * 33, -8}, 1.2f, {0, 1, -.3f});
        for (int k = 0; k < 2; ++k) {
            const bool egg = eggs > (s < 0 ? k : k + 2);
            pl.Box(D(3), {s * (20 + 5.f * k), -1}, 4, 4, egg ? Ink{kGold, 1, .1f} : Ink{0, 1, -.85f});
        }
    }
    // The hourglass, turned as one piece.
    const Glass gl = Hourglass(g, elapsed);
    const Point hg{x, y - 19};
    HexFill(cv.At(D(3)), hg, 14, 0, {0, 1, -.95f});
    HexEdges(cv.At(D(4)), hg, 14, 0, 1.2f, -.3f, flash);
    {
        const Plate gp{cv, {hg, std::cos(gl.angle), std::sin(gl.angle), 1, 1}};
        const Ink sand{gl.gold ? kGold : 0u, 1, gl.gold ? -.05f : -.25f};
        if (gl.top > .02f) {
            const float q = std::sqrt(gl.top);
            gp.Fill(D(5), std::array<Point, 3>{{{-7 * q, -9 * q}, {7 * q, -9 * q}, {0, 0}}}, 3, sand);
        }
        if (gl.bottom > .02f) {
            const float lv = 9 * std::sqrt(1 - gl.bottom);
            gp.Fill(D(5), std::array<Point, 4>{{{-7 * lv / 9, lv}, {7 * lv / 9, lv}, {7, 9}, {-7, 9}}}, 3, sand);
            if (gl.flowing && gl.top > .02f) gp.Box(D(6), {0, lv * .5f}, 1, lv, sand);
        }
        constexpr Point bulb[] = {{-7, -9}, {7, -9}, {0, 0}, {-7, 9}, {7, 9}};
        gp.Edge(D(6), bulb[0], bulb[1], 1.2f, {0, 1, .1f});
        gp.Edge(D(6), bulb[1], bulb[3], 1.2f, {0, 1, .1f});
        gp.Edge(D(6), bulb[0], bulb[4], 1.2f, {0, 1, .1f});
        gp.Edge(D(6), bulb[3], bulb[4], 1.2f, {0, 1, .1f});
        gp.Box(D(7), {0, -10}, 17, 2, lit(.15f));
        gp.Box(D(7), {0, 10}, 17, 2, lit(.15f));
    }
    if (angry) {
        constexpr Point crack[] = {{-30, -38}, {-24, -30}, {-28, -22}, {-20, -14}};
        for (int k = 0; k < 3; ++k) pl.Edge(D(8), crack[k], crack[k + 1], 1.3f, {0, 1, .5f});
        for (int k = 0; k < 3; ++k) {
            const float u = ((elapsed + k * 260u) % 780u) / 780.f;
            pl.Box(D(8), {4.f + k * 2, -9 + 26 * u}, 1.6f, 2, {gl.gold ? kGold : 0u, .7f * (1 - u), -.1f});
        }
    }

    // Waist and cephalothorax; the legs are riveted to it.
    pl.Box(D(8), {0, 6}, 12, 6, {0, 1, -.86f});
    constexpr std::array<Point, 8> head{{{-21, 6}, {21, 6}, {35, 13}, {36, 27}, {22, 38}, {-22, 38}, {-36, 27}, {-35, 13}}};
    pl.Fill(D(9), head, 6, {0, 1, -.62f});
    pl.Hull(D(10), head, 2.8f, .1f, flash, true);
    pl.Box(D(11), {0, 9}, 34, 1.2f, {0, 1, .62f});
    for (int leg = 0; leg < 6; ++leg) {
        const WidowLeg w = LegOf(leg);
        pl.Box(D(11), w.hip, 5, 5, lit(.28f));
    }

    // Eight lenses, no mouth. One small lens follows the ship; the big pair lights on a move.
    const float look = std::clamp((g.ship - x) / 260.f, -1.f, 1.f);
    const int watch = static_cast<int>(std::lround((look + 1) * 2.5f));
    constexpr Point eyes[] = {{-13, -5}, {-16, 2}, {-10, 6}, {10, 6}, {16, 2}, {13, -5}};
    for (int k = 0; k < 6; ++k) {
        const Point p{eyes[k].x, 25 + eyes[k].y};
        pl.Box(D(12), p, 4.4f, 4.4f, {0, 1, -.9f});
        pl.Box(D(13), p, 2.4f, 2.4f, {0, 1, k == watch ? .85f : -.35f});
    }
    const Ink big = hot ? Ink{0, 1, 1} : firing ? Ink{kGold, 1, .2f} : Ink{0, 1, .3f};
    for (float s : {-1.f, 1.f}) {
        pl.Box(D(12), {s * 5, 25}, 7.5f, 7.5f, {0, 1, -.92f});
        pl.Box(D(13), {s * 5, 25}, 4.6f, 4.6f, big);
        pl.Box(D(14), {s * 5 - 1, 24}, 1.4f, 1.4f, {0, 1, 1});
    }
    // Palps twitch; the spinneret under them is where the volleys leave.
    for (float s : {-1.f, 1.f}) {
        const float tw = std::sin(t * (angry ? 14.f : 6.f) + s) * 2.2f;
        pl.Edge(D(10), {s * 21, 33}, {s * 27, 40 + tw}, 2.2f, lit(-.1f), true);
        pl.Edge(D(10), {s * 27, 40 + tw}, {s * 23, 46 + tw}, 2.2f, lit(-.1f), true);
        pl.Box(D(11), {s * 23, 46 + tw}, 2.4f, 2.4f, {0, 1, .3f});
    }
    pl.Box(D(10), {0, 36}, 17, 8, lit(.05f));
    pl.Box(D(11), {0, 36}, 15, 6, {0, 1, -.55f});
    for (int k = 0; k < 3; ++k) {
        const float sx = std::fmod(k * 4.6f + elapsed * (firing ? .05f : .008f), 13.8f) - 6.9f;
        pl.Box(D(12), {sx, 41}, 1.8f, 5, {firing ? kGold : 0u, 1, .15f});
    }
    if (elapsed < g.flashUntil) Flash(cv.At(z::pupil + z::under), {x, y}, 46, {0, Progress(g.flashUntil - elapsed, 65), 1});
}

// A web on the deck: half an orb web standing on the floor over the exact slow zone.
inline void FloorWeb(Canvas cv, const Game& g, const WebZone& w, unsigned elapsed)
{
    const auto& sp = g.spider;
    const float grow = EaseOut(Progress(elapsed - sp.webStart, 350));
    const float fade = w.endAt > elapsed ? (std::min)(1.f, (w.endAt - elapsed) / 300.f) : 0.f;
    const float a = fade;
    const float lo = (std::max)(0.f, w.x - w.halfW), hi = (std::min)(kWidth, w.x + w.halfW);
    const Point hub{w.x, kFloor + 2};
    cv.At(z::zone).Rect({(lo + hi) * .5f, kFloor - 8}, hi - lo, 18, {kMirror, .06f * a});
    cv.At(z::halo).Rect({(lo + hi) * .5f, kFloor}, hi - lo, 2.4f, {kMirror, .75f * a, .1f});
    if (!Room(cv, g, 4, 24)) return;
    const auto rim = [&](int k, float t) {
        const float ang = 3.14159265f + k * 3.14159265f / 6;
        return Point{hub.x + (w.halfW - 2) * t * grow * std::cos(ang), hub.y + 46.f * t * grow * std::sin(ang)};
    };
    const Canvas silk = cv.At(z::halo + z::under * .5f);
    for (int k = 1; k < 6; ++k) silk.Line(hub, rim(k, 1), 1.1f, {kMirror, .42f * a, .1f});
    for (int k = 0; k < 6; ++k) silk.Line(rim(k, .5f), rim(k + 1, .5f), 1.1f, {kMirror, .32f * a, .1f});
    for (int k = 0; k < 6; ++k) {
        // The rim strand sags a little toward the hub between the spokes.
        const Point p = rim(k, 1), q = rim(k + 1, 1), m = Mix(Mix(p, q, .5f), hub, .07f);
        silk.Line(p, m, 1.2f, {kMirror, .5f * a, .1f});
        silk.Line(m, q, 1.2f, {kMirror, .5f * a, .1f});
    }
    for (int k = 0; k < 3; ++k) {
        const float u = std::fmod(elapsed * .00035f + k / 3.f, 1.f);
        cv.At(z::halo + z::under * .75f).Rect(rim(static_cast<int>(1 + u * 4), .5f + .5f * Hash(k, 9)), 2.8f, 2.8f, {kMirror, .85f * a, .4f});
    }
}

// A cocoon: silk windings are its health; the seam goes gold, then red just before it hatches.
inline void DrawCocoon(Canvas cv, const Game& g, const Cocoon& c, unsigned elapsed)
{
    const auto& core = g.enemies[0];
    // Spun out of the spinneret on a dragline while it drops; then it hangs from the ceiling.
    if (c.y < c.targetY - .5f) cv.At(z::adds - z::under).Line({core.x, core.y + 40}, {c.x, c.y - 22}, 1, {0, .5f});
    else cv.At(z::adds - z::under).Line({c.x, kCeilY}, {c.x, c.y - 22}, 1.1f, {0, .45f});
    if (!Room(cv, g, 24, 2)) {
        cv.At(z::adds).Rect({c.x, c.y}, 20, 40, {0, 1, -.6f});
        return;
    }
    const Plate pl{cv, {{c.x, c.y}, 1, 0, 1, 1}};
    constexpr std::array<Point, 8> shell{{{0, -21}, {9, -13}, {11, 3}, {7, 16}, {0, 22}, {-7, 16}, {-11, 3}, {-9, -13}}};
    pl.Fill(z::adds, shell, 6, {0, 1, -.78f});
    pl.Hull(z::adds + 1 / 64.f, shell, 2.2f, .02f);
    const unsigned left = c.hatchAt > elapsed ? c.hatchAt - elapsed : 0;
    const float rate = 900 - 730 * std::clamp(1 - left / 2000.f, 0.f, 1.f);
    const float beat = (std::max)(0.f, 1 - std::fmod(static_cast<float>(elapsed), rate) / rate * 4);
    pl.Box(z::adds + 2 / 64.f, {0, 2}, 6, 10, {0, .2f + .55f * beat, .2f});
    for (int k = 0; k < 3; ++k) {
        const float wy = -9.f + k * 9;
        if (k < c.hp) {
            cv.At(z::adds + 3 / 64.f).Turned({c.x, c.y + wy}, 23, 3, k % 2 ? .35f : -.35f, {0, 1, .28f});
        } else {
            cv.At(z::adds + 3 / 64.f).Turned({c.x - 8, c.y + wy + 3}, 7, 2, .9f, {0, 1, -.15f});
            cv.At(z::adds + 3 / 64.f).Turned({c.x + 8, c.y + wy + 4}, 7, 2, -1.f, {0, 1, -.15f});
        }
    }
    if (left < 800) {
        const bool red = left < 250;
        cv.At(z::addsCore).Rect({c.x, c.y}, 2, 30, {red ? kDanger : kGold, red ? 1.f : .55f + .45f * std::sin(elapsed / 40.f), .15f});
    }
}

// A spiderling: a small tick that scurries at the ship and bursts; the floor mark is its blast.
inline void DrawTick(Canvas cv, const Game& g, const Spiderling& s, unsigned elapsed)
{
    const bool boom = s.burstAt && elapsed >= s.burstAt;
    if (boom) {
        const float u = Progress(elapsed - s.burstAt, 150);
        cv.At(z::halo).Rect({s.x, kDeck - 14}, kSpiderBlast * 2 * (.5f + .5f * u), 72 * (1 - u) + 8, {kDanger, .4f * (1 - u) + .2f});
        Flash(cv.At(z::adds), {s.x, kDeck}, 30 * (1 + u), {0, 1 - u, 1});
        return;
    }
    if (s.landed) {
        const bool red = s.burstAt && s.burstAt - elapsed < 200;
        FloorBrackets(cv.At(z::zone), s.x, kSpiderBlast, {red ? kDanger : kGold, red ? 1.f : .8f, .2f});
    }
    if (!Room(cv, g, 10, 0)) {
        cv.At(z::adds).Rect({s.x, s.y}, 13, 10, {0, 1, -.4f});
        return;
    }
    for (float side : {-1.f, 1.f}) for (int k = 0; k < 3; ++k) {
        const float a = side * (.5f + k * .42f) + std::sin(elapsed / 45.f + k + side) * (s.landed ? .35f : .1f);
        cv.At(z::adds).Turned({s.x + side * 5 + std::sin(a) * 3, s.y + (k - 1) * 3.f}, 8, 1.6f, a + (side > 0 ? 0.f : 3.14159f), {0, 1, -.05f});
    }
    cv.At(z::adds + 1 / 64.f).Rect({s.x, s.y}, 13, 10, {0, 1, .1f});
    cv.At(z::adds + 2 / 64.f).Rect({s.x, s.y}, 11, 8, {0, 1, -.62f});
    cv.At(z::addsCore).Rect({s.x, s.y - 1}, 2.6f, 2.6f, {kGold, s.landed && elapsed % 160 < 80 ? 1.f : .5f, .3f});
}

template<class Text>
void DrawSpider(Canvas cv, const Game& g, unsigned elapsed, Text text)
{
    const auto& sp = g.spider;
    const bool anySlam = std::any_of(sp.slams.begin(), sp.slams.end(), [](const LegSlam& sl) { return sl.on; });
    const bool anyWeb = std::any_of(sp.webs.begin(), sp.webs.end(), [](const WebZone& w) { return w.on; });
    const bool anyCoc = std::any_of(sp.cocoons.begin(), sp.cocoons.end(), [](const Cocoon& c) { return c.alive; });
    text(605, 19, anySlam ? "STRIKE" : anyWeb ? "WEB" : anyCoc ? "BROOD" : "HUNT", 1);
    const float flash = elapsed < g.flashUntil ? .95f : -1.f;
    const Canvas zone = cv.At(z::zone);

    // The ceiling the legs stand on.
    cv.At(z::backing - 2 / 64.f).Rect({kWidth / 2, kCeilY - 3}, kWidth, 3, {0, 1, -.25f});

    for (const auto& w : sp.webs) if (w.on) FloorWeb(cv, g, w, elapsed);

    // The two gaps the volley leaves: exact edges, and chevrons pointing into them.
    if (elapsed >= sp.guideAt && elapsed < sp.clearAt) {
        const float gap = WebGap(sp, static_cast<float>(elapsed - sp.webStart));
        const float half = WebHalfGap(g.level);
        for (float centre : {gap, kWidth - gap}) {
            for (float side : {-1.f, 1.f}) {
                const float edge = centre + side * half;
                cv.At(z::core).Rect({edge, kDeck + 19}, 3, 13, {kSafe, .95f, .35f});
                cv.At(z::core).Rect({edge - side * 6, kDeck + 25}, 15, 3, {kSafe, .95f, .35f});
            }
            for (int k = 0; k < 2; ++k) {
                const float cy = kDeck - 44 + k * 9 + std::fmod(elapsed / 60.f, 9.f);
                zone.Line({centre - 6, cy - 3}, {centre, cy + 2}, 2, {kSafe, .8f, .1f});
                zone.Line({centre, cy + 2}, {centre + 6, cy - 3}, 2, {kSafe, .8f, .1f});
            }
        }
    }

    // STRIKE: all five marks show at once, numbered; each closes gold, then the leg lands.
    const float slamRadius = 36.f + 3.f * g.level;
    constexpr const char* order[] = {"1", "2", "3", "4", "5"};
    for (int i = 0; i < 5; ++i) {
        const auto& sl = sp.slams[i];
        if (!sl.hitAt || elapsed >= sl.endAt + 500) continue;
        if (!sl.on && elapsed < sl.endAt) continue;
        if (elapsed < sl.warnAt) {
            zone.Rect({sl.x, kFloor - 2}, slamRadius * 2, 1.5f, {0, .3f});
            zone.Rect({sl.x, kFloor - 10}, 1.5f, 10, {0, .3f});
            cv.TextBehind({sl.x, kFloor - 26}, order[i], {0, .45f});
        } else if (elapsed < sl.hitAt) {
            const float u = Progress(elapsed - sl.warnAt, sl.hitAt - sl.warnAt);
            FloorBrackets(zone, sl.x, slamRadius * (1.6f - .6f * u), {kGold, .95f, .2f});
            zone.Rect({sl.x, kFloor - 1}, slamRadius * 2, 4, {kGold, .5f + .4f * u, 0});
            cv.At(z::halo).Rect({sl.x, kDeck - 28}, 20, 3, {kGold, elapsed % 140 < 70 ? 1.f : .6f, .1f});
            cv.TextBehind({sl.x, kFloor - 26}, order[i], {kGold, .7f});
        } else if (elapsed < sl.endAt) {
            const float u = Progress(elapsed - sl.hitAt, sl.endAt - sl.hitAt);
            cv.At(z::halo).Rect({sl.x, kDeck - 12}, slamRadius * 2, 48, {kDanger, .3f});
            cv.At(z::beam).Rect({sl.x, kFloor - 2}, slamRadius * 2, 8, {kDanger, 1, .25f});
            if (Room(cv, g, 3, 5)) Flash(cv.At(z::adds - z::under), {sl.x, kFloor - 6}, slamRadius * (1 - .5f * u), {kDanger, 1, .6f});
            if (Room(cv, g, 0, 5)) for (int k = 0; k < 5; ++k) {
                const float a = -3.14159f + k * .785398f;
                cv.At(z::beam).Line({sl.x, kFloor}, {sl.x + std::cos(a) * slamRadius * 1.2f, kFloor + std::sin(a) * 14}, 1.6f, {kDanger, .9f, .3f});
            }
        } else {
            zone.Rect({sl.x, kFloor}, slamRadius * 2, 3, {0, .4f * (1 - Progress(elapsed - sl.endAt, 500))});
        }
    }

    for (int leg = 0; leg < 6; ++leg) DrawWidowLeg(cv, g, leg, elapsed, flash);
    DrawWidowBody(cv, g, elapsed);
    for (const auto& c : sp.cocoons) if (c.alive) DrawCocoon(cv, g, c, elapsed);
    for (const auto& s : sp.spiderlings) if (s.alive) DrawTick(cv, g, s, elapsed);
}

// The widow's lair: the ceiling hung with silk and dew, corner webs, egg sacs that warm up
// before BROOD, and a memory dump down the sides. Drawn last; it gives way first.
inline void SpiderFx(Canvas c, const Game& g, unsigned elapsed)
{
    const unsigned age = elapsed - g.waveAt;
    const float t = elapsed * .001f;
    const Canvas bg = c.At(.75f);
    // Fresh volleys keep a short trail and a hot centre; under load the trails go first.
    const auto count = std::count_if(g.hostile.begin(), g.hostile.end(), [](const Shot& s) { return s.on; });
    if (c.Fits(count + 4, count + 4)) for (const auto& s : g.hostile) {
        if (!s.on) continue;
        const float v = (std::max)(1.f, std::hypot(s.dx, s.dy));
        c.At(z::shots - z::under).Line({s.x - s.dx / v * 18, s.y - s.dy / v * 18}, {s.x, s.y}, 1.2f, {0, .5f, -.05f});
        c.At(z::shots + 1 / 64.f).Rect({s.x, s.y}, 2.4f, 2.4f, {0, 1, .9f});
    }
    if (c.Fits(12, 0)) Gradient(c.At(.625f), {kWidth / 2, kHudY + 100}, kWidth, 190, 7, {0, .06f}, .005f);
    // Silk sagging between the ceiling beams.
    if (bg.Fits(4, 24)) for (float sx = 0; sx < kWidth; sx += 115) {
        bg.Line({sx, kCeilY}, {sx + 57, kCeilY + 6}, 1.4f, {0, .3f});
        bg.Line({sx + 57, kCeilY + 6}, {sx + 115, kCeilY}, 1.4f, {0, .3f});
    }
    // Dew on hanging threads.
    if (bg.Fits(12, 12)) for (int k = 0; k < 8; ++k) {
        const float hx = 57 + k * 115 + (Hash(k, 1) - .5f) * 30, len = 34 + 50 * Hash(k, 2), sw = std::sin(t * 1.1f + k) * 4;
        bg.Line({hx, kCeilY + 5}, {hx + sw, kCeilY + 5 + len}, 1, {0, .2f});
        bg.Rect({hx + sw, kCeilY + 6 + len}, 3, 3, {0, .3f + .3f * (std::max)(0.f, std::sin(t * 2 + k * 1.7f)), .3f});
    }
    // Corner webs: four spokes, two rings, a drop running down each spoke.
    constexpr Point rays[] = {{1, 0}, {.86f, .36f}, {.5f, .78f}, {0, 1}};
    for (float side : {-1.f, 1.f}) {
        if (!bg.Fits(8, 16)) break;
        const Point o{side < 0 ? 2.f : kWidth - 2, kCeilY + 6};
        const auto at = [&](Point r, float s) { return Point{o.x + side * 300 * r.x * s, o.y + 300 * r.y * s}; };
        for (const Point r : rays) bg.Line(o, at(r, 1), 1.6f, {0, .13f});
        for (float s : {.4f, .8f}) for (int k = 1; k < 4; ++k) bg.Line(at(rays[k - 1], s), at(rays[k], s), 1.4f, {0, .13f});
        for (int k = 0; k < 4; ++k) {
            const float u = ((age + k * 600u + (side > 0 ? 300u : 0u)) % 2700u) / 2700.f;
            bg.Rect(at(rays[k], u), 4, 4, {0, .35f * Pulse(age + k * 600u, 2700), .3f});
        }
    }
    // Egg sacs in the upper corners: they warm gold while BROOD loads.
    const float warm = EggsLoaded(g, elapsed) / 4.f;
    constexpr Point sacs[] = {{132, 112}, {158, 98}, {112, 92}, {788, 112}, {762, 98}, {808, 92}};
    for (int k = 0; k < 6 && bg.Fits(8, 2); ++k) {
        const Point p{sacs[k].x + std::sin(t * .9f + k) * 1.5f, sacs[k].y};
        bg.Line({p.x, kCeilY + 5}, {p.x, p.y - 8}, 1, {0, .2f});
        const Plate pl{bg, {p, 1, 0, 1, 1}};
        pl.Fill(.75f, Oval<8>({0, 0}, 6, 9), 3, {warm > 0 ? kGold : 0u, .14f + .2f * warm, -.2f});
    }
    // A memory dump down both sides.
    constexpr const char* codes[] = {"0A10", "0A17", "0A24", "0A31", "0A38", "0A45"};
    for (int i = 0; i < 6; ++i) for (float side : {-1.f, 1.f}) {
        if (!bg.Fits(0, 0, 8)) break;
        bg.TextBehind({kWidth / 2 + side * 399, 348.f + 36 * i}, codes[i], {0, .1f + .12f * Pulse(age + 260 * i, 2400)});
    }
}

// A web dart: ARACHNID's round, a diamond (trail and centre come from SpiderFx).
inline void Dart(Canvas c, Point p)
{
    c.Turned(p, 11, 11, .785398f, {kDanger, 1, .08f});
}

} // namespace art
} // namespace sector
