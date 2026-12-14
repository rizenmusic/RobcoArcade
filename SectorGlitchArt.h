#pragma once
#include "SectorCoilArt.h"

// GLITCH «Осколки» and the shapes HIVE's comb shares. Everything here reads the simulation and
// the clock; nothing advances gameplay or spends its random numbers.
namespace sector {
namespace art {

// ---- shared shapes -------------------------------------------------------------------------

// A segment from the box pool, stretched by half its weight so corners close.
inline void Seg(Canvas c, Point a, Point b, float w, Ink ink)
{
    const float dx = b.x - a.x, dy = b.y - a.y, len = std::hypot(dx, dy);
    if (len < 0.3f) return;
    c.Turned(Mix(a, b, 0.5f), len + w, w, std::atan2(dy, dx), ink);
}

// Dashes from the beam pool; `phase` (0..1) walks them along the line.
inline void Dashed(Canvas c, Point a, Point b, int dashes, float w, Ink ink, float phase = 0)
{
    if (dashes < 1 || !c.Fits(0, dashes)) return;
    phase -= std::floor(phase);
    for (int k = 0; k < dashes; ++k) {
        const float u0 = (k + phase) / dashes, u1 = (std::min)(1.f, u0 + 0.55f / dashes);
        if (u0 >= 1) continue;
        c.Line(Mix(a, b, u0), Mix(a, b, u1), w, ink);
    }
}

// Pointy-top hexagon corner k (rot turns it clockwise; rot = 30 degrees gives a flat top).
inline Point HexPoint(Point o, float r, float rot, int k)
{
    const float a = -1.5707963f + k * 1.0471976f + rot;
    return {o.x + r * std::cos(a), o.y + r * std::sin(a)};
}

// A solid hexagon: three turned boxes, each spanning a pair of opposite sides.
inline void HexFill(Canvas c, Point o, float r, float rot, Ink ink)
{
    for (int k = 0; k < 3; ++k) c.Turned(o, r * 1.7320508f, r, rot + k * 1.0471976f, ink);
}

// Hexagon outline from the beam pool, lit from above. Each side on its own tiny depth step.
inline void HexEdges(Canvas c, Point o, float r, float rot, float w, float light, float flash = -1, unsigned rgb = 0, float alpha = 1)
{
    if (!c.Fits(0, 6)) return;
    for (int k = 0; k < 6; ++k) {
        const Point a = HexPoint(o, r, rot, k), b = HexPoint(o, r, rot, k + 1);
        const float dx = b.x - a.x, dy = b.y - a.y, e = w * 0.5f / (std::max)(0.01f, std::hypot(dx, dy));
        const float ny = ((a.y + b.y) * 0.5f - o.y) / (r * 0.866f); // -1 faces up ... +1 faces down
        c.At(c.depth + k / 1024.f).Line({a.x - dx * e, a.y - dy * e}, {b.x + dx * e, b.y + dy * e}, w,
                                         {rgb, alpha, (std::max)(light - 0.32f * ny, flash)});
    }
}

// Two short brackets on the floor around the exact hit width.
inline void FloorBrackets(Canvas c, float x, float r, Ink ink)
{
    for (float s : {-1.f, 1.f}) {
        c.Rect({x + s * r, kDeck + 14}, 2.5f, 12, ink);
        c.Rect({x + s * (r - 5), kDeck + 20}, 10, 2.5f, ink);
    }
}

// ---- GLITCH: one broken screen ---------------------------------------------------------------
// The core is the middle of the glass; the wings are the two pieces that broke off along the
// same cracks. In OVERLOAD the wings stop at +-106 from the core and the cracks meet exactly.
// Points are in assembled coordinates about the core centre.
constexpr float kShard = 106.f;
constexpr std::array<Point, 7> kCrackL{{{-61, -32}, {-55, -21}, {-65, -11}, {-56, -1}, {-66, 9}, {-57, 19}, {-61, 32}}};
constexpr std::array<Point, 7> kCrackR{{{61, -32}, {56, -23}, {66, -12}, {57, -2}, {67, 8}, {58, 20}, {61, 32}}};
constexpr std::array<Point, 22> kCoreGlass{{
    {-61, -32}, {-26, -32}, {-21, -38}, {21, -38}, {26, -32},
    {61, -32}, {56, -23}, {66, -12}, {57, -2}, {67, 8}, {58, 20}, {61, 32},
    {16, 32}, {12, 40}, {-12, 40}, {-16, 32},
    {-61, 32}, {-57, 19}, {-66, 9}, {-56, -1}, {-65, -11}, {-55, -21}}};
constexpr std::array<Point, 11> kShardL{{
    {-145, -32}, {-61, -32}, {-55, -21}, {-65, -11}, {-56, -1}, {-66, 9}, {-57, 19}, {-61, 32},
    {-145, 32}, {-151, 26}, {-151, -26}}};
constexpr std::array<Point, 11> kShardR{{
    {61, -32}, {56, -23}, {66, -12}, {57, -2}, {67, 8}, {58, 20}, {61, 32},
    {145, 32}, {151, 26}, {151, -26}, {145, -32}}};
// The ghost cores of DESYNC: the same outline with the cracks straightened.
constexpr std::array<Point, 8> kGhostGlass{{{-61, -32}, {-21, -38}, {21, -38}, {61, -32}, {61, 32}, {12, 40}, {-12, 40}, {-61, 32}}};

struct Piece {
    const Point* p = nullptr;
    int n = 0;
    Point off{};     // where assembled (0,0) is on screen
    int side = 0;    // -1 sniper shard, +1 operator shard, 0 core
    float roll = 0;  // the shards' rows roll out of step until they lock on
};

// Where the row at screen height y crosses the piece.
inline bool GlassSpan(const Piece& s, float y, float& lo, float& hi)
{
    lo = 1e9f, hi = -1e9f;
    for (int k = 0; k < s.n; ++k) {
        const Point a{s.p[k].x + s.off.x, s.p[k].y + s.off.y};
        const Point b{s.p[(k + 1) % s.n].x + s.off.x, s.p[(k + 1) % s.n].y + s.off.y};
        if ((a.y > y) == (b.y > y)) continue;
        const float x = a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
        lo = (std::min)(lo, x), hi = (std::max)(hi, x);
    }
    return hi > lo;
}

// A row of the picture in assembled x, cut to whatever part of the glass this piece holds.
inline void GlassRow(Canvas c, const Piece& s, float x0, float x1, float y, float h, Ink ink, float inset = 2)
{
    float lo, hi;
    const float sy = s.off.y + y;
    if (!GlassSpan(s, sy, lo, hi)) return;
    const float a = (std::max)(s.off.x + x0, lo + inset), b = (std::min)(s.off.x + x1, hi - inset);
    if (b > a) c.Rect({(a + b) * 0.5f, sy}, b - a, h, ink);
}

// The glass in 6 px bands: the case shade at the hood, neck and margins, the dark screen in
// the middle band (the picture's rows make its scanlines).
inline void GlassCase(Canvas c, const Piece& s, float flash)
{
    float y0 = 1e9f, y1 = -1e9f;
    for (int k = 0; k < s.n; ++k) y0 = (std::min)(y0, s.p[k].y), y1 = (std::max)(y1, s.p[k].y);
    const int rows = static_cast<int>(std::ceil((y1 - y0) / 6.f));
    const float h = (y1 - y0) / rows;
    for (int r = 0; r < rows; ++r) {
        const float y = y0 + (r + 0.5f) * h;
        const bool screen = std::fabs(y) < 24;
        GlassRow(c, s, -1e4f, 1e4f, y, h + 0.6f, {0, 1, screen ? (flash > 0 ? -0.6f : -0.93f) : -0.72f}, screen ? 1.2f : 0.f);
    }
}

// The rim of a piece from the beam pool, lit from above (faces turned up catch the light).
inline void GlassHull(Canvas c, const Piece& s, float w, float light, float flash)
{
    if (!c.Fits(0, s.n)) return;
    Point m{0, 0};
    for (int k = 0; k < s.n; ++k) m.x += s.p[k].x / s.n, m.y += s.p[k].y / s.n;
    for (int k = 0; k < s.n; ++k) {
        const Point a = s.p[k], b = s.p[(k + 1) % s.n];
        const float dx = b.x - a.x, dy = b.y - a.y, len = (std::max)(0.01f, std::hypot(dx, dy));
        float ny = dx / len;
        if (-dy / len * ((a.x + b.x) * 0.5f - m.x) + ny * ((a.y + b.y) * 0.5f - m.y) < 0) ny = -ny;
        const float e = w * 0.5f / len;
        c.At(c.depth + k / 1024.f).Line({s.off.x + a.x - dx * e, s.off.y + a.y - dy * e}, {s.off.x + b.x + dx * e, s.off.y + b.y + dy * e},
                                         w, {0, 1, (std::max)(light - 0.32f * ny, flash)});
    }
}

template<std::size_t N>
void PathLine(Canvas c, const std::array<Point, N>& pts, Point off, float w, Ink ink)
{
    if (!c.Fits(0, N - 1)) return;
    for (std::size_t k = 1; k < N; ++k)
        c.Line({pts[k - 1].x + off.x, pts[k - 1].y + off.y}, {pts[k].x + off.x, pts[k].y + off.y}, w, ink);
}

// How the eye on the glass looks this frame. Mood is the eye: it squints on a trace, narrows on
// a lock, opens wide in OVERLOAD, tears in RAGE and goes out like a picture tube on ERROR.
struct GlassEye {
    float open = 1, vy = 1, halfW = 132, inner = 44, lit = 0.15f, dim = -0.52f, pupil = 13;
    int pupilRows = 1;
    float tear = 0;
    float line = 0, dot = 0, snow = 0; // ERROR: the picture collapses to a line, then a dot
    bool off = false;
};

inline GlassEye EyeOf(const Game& g, unsigned elapsed)
{
    const auto& z = g.glitch;
    const unsigned age = elapsed - g.waveAt;
    GlassEye e;
    const auto& s = z.sniper;
    const bool joining = z.linked() && (z.merged() || elapsed + 570 >= z.mergeAt);
    const bool rest = z.restAt && elapsed >= z.restAt && !joining;
    if (s.active()) e.open = s.tracking ? 0.55f : (s.fired ? 0.75f : 0.36f);
    if (rest) e.open = 0.7f, e.lit = -0.05f, e.pupil = 9;
    if (g.attacker == 0) {
        const float u = Progress(elapsed - g.warningAt, (std::max)(1u, g.nextAttack - g.warningAt));
        e.pupil = 13 - 6 * u, e.lit = 0.15f + 0.3f * u;
    }
    if (!z.linked()) {
        e.lit = 0.3f, e.pupil = 15;
        if (age % 700 < 240) e.tear = 1;
    }
    if (z.merged()) {
        const unsigned m = elapsed - z.mergedAt;
        const float v = (std::min)(Smooth(Progress(m > 480 ? m - 480 : 0, 400)), z.fold(elapsed));
        e.inner = 44 + 88 * v, e.lit = 0.15f + 0.35f * v, e.dim = -0.52f + 1.02f * v;
        e.pupil = 13 + 13 * v, e.pupilRows = v > 0.5f ? 2 : 1;
    }
    if (age % 2900 < 110 && !joining && !s.active()) e.open = 0.12f;
    if (elapsed < z.breakUntil) e.tear = 1;
    if (z.stunned(elapsed)) {
        // A picture tube switched off and on: collapse, line, dot, snow, warm-up.
        const unsigned at = z.stunAt && z.stunAt <= elapsed ? z.stunAt : elapsed;
        const unsigned life = (std::max)(1u, z.stunnedUntil - at);
        const float f = Progress(elapsed - at, life);
        if (f < 0.2f) e.vy = 1 - Smooth(f / 0.2f);
        else if (f < 0.45f) e.off = true, e.line = 1 - Smooth((f - 0.2f) / 0.25f);
        else if (f < 0.65f) e.off = true, e.dot = 1 - (f - 0.45f) / 0.2f;
        else if (f < 0.85f) e.off = true, e.snow = 1;
        else e.vy = Back((f - 0.85f) / 0.15f);
    }
    return e;
}

inline void GlassPicture(Canvas c, const Piece& s, const GlassEye& e, float px, unsigned elapsed)
{
    const Canvas dim = c, lit = c.At(c.depth + 1 / 64.f), hot = c.At(c.depth + 2 / 64.f);
    if (e.off) {
        if (e.line > 0) {
            GlassRow(hot, s, -132 * e.line, 132 * e.line, 0, 3, {0, 1, 1});
            GlassRow(lit, s, -132 * e.line, 132 * e.line, 0, 9, {0, 0.25f, 0.4f});
        }
        if (e.dot > 0 && s.side == 0) {
            hot.Rect(s.off, 6, 6, {0, e.dot, 1});
            lit.Rect(s.off, 16, 16, {0, e.dot * 0.2f, 0.4f});
        }
        if (e.snow > 0) for (int k = 0; k < 6; ++k) {
            const float a = Hash(k + 11 * (s.side + 2), elapsed / 70), b = Hash(k + 31 * (s.side + 2), elapsed / 70 + 5);
            GlassRow(lit, s, -150 + a * 300, -147 + a * 300, -22 + b * 44, 2, {0, 0.45f, 0.1f});
        }
        return;
    }
    for (int i = -4; i <= 4; ++i) {
        const float prof = std::sqrt((std::max)(0.f, 1 - (i / 4.6f) * (i / 4.6f)));
        const float y = i * 4.6f * e.open * e.vy + s.roll * (i % 2 ? 1.f : -1.f);
        if (std::fabs(y) > 23) continue;
        const float dx = e.tear > 0 ? (Hash(i + 7, elapsed / 60) - 0.5f) * 14.f * e.tear : 0.f;
        if (e.tear > 0 && s.side == 0) {
            GlassRow(dim, s, -e.halfW * prof + dx - 2, e.halfW * prof + dx - 2, y - 1.5f, 2, {kMirror, 0.3f});
            GlassRow(dim, s, -e.halfW * prof + dx + 2, e.halfW * prof + dx + 2, y + 1.5f, 2, {kCorridor, 0.3f});
        }
        if (e.inner < e.halfW) GlassRow(dim, s, -e.halfW * prof + dx, e.halfW * prof + dx, y, 2.2f, {0, 1, e.dim});
        GlassRow(lit, s, -e.inner * prof + dx, e.inner * prof + dx, y, 2.4f, {0, 1, e.lit});
        if (std::abs(i) <= e.pupilRows) GlassRow(hot, s, px - e.pupil / 2 + dx, px + e.pupil / 2 + dx, y, 3, {0, 1, 0.95f});
    }
}

// A dead pixel: the hostile round of GLITCH. Its colour channels slip a little, frame to frame.
inline void DeadPixel(Canvas c, Point p, unsigned elapsed, int seed, bool fracture)
{
    const bool odd = ((elapsed / 70) + seed) % 2;
    const float side = odd ? 1.f : -1.f;
    const float j = Hash(seed, elapsed / 90) > 0.85f ? 2.f : 0.f;
    c.At(c.depth - 1 / 64.f).Line({p.x + side * 2.5f + j - 4.5f, p.y}, {p.x + side * 2.5f + j + 4.5f, p.y}, 9, {odd ? kMirror : kCorridor, 0.45f});
    c.Rect({p.x + j, p.y}, 8, 8, {kDanger, 1, 0.08f});
    if (fracture) c.At(c.depth + 1 / 64.f).Rect({p.x + j, p.y}, 1.5f, 8, {0, 1, -0.9f});
}

template<class Text>
void DrawGlitch(Canvas cv, const Game& g, unsigned elapsed, Text text)
{
    const auto& z = g.glitch;
    const auto& core = g.enemies[0];
    const unsigned age = elapsed - g.waveAt;
    const bool stun = z.stunned(elapsed);
    const bool joining = z.linked() && (z.merged() || elapsed + 570 >= z.mergeAt);
    const bool rest = z.restAt && elapsed >= z.restAt && !joining;
    const bool cloning = z.cloning(elapsed);
    const auto& s = z.sniper;
    const auto& b = z.bomb;
    const float blink = elapsed % 160 < 80 ? 1.f : 0.5f;
    const float flash = elapsed < g.flashUntil ? 0.9f : -1.f;
    const float fold = z.fold(elapsed);
    const auto D = [](float k) { return z::backing + k / 32.f; };
    text(605, 19, stun ? "ERROR" : elapsed < z.breakUntil ? "BREAK" : joining ? "OVERLOAD" :
        rest ? "IDLE" : cloning ? "DESYNC" : !z.linked() ? "RAGE" :
        s.active() ? (s.tracking ? "TRACE" : "LOCK") : b.impact ? "BOMB" : "LINK", 1);

    const GlassEye eye = EyeOf(g, elapsed);
    const float jit = stun && !eye.off && eye.vy < 1 ? (Hash(3, elapsed / 40) - 0.5f) * 3.f : 0.f;
    const Point c0{core.x + jit, core.y};
    std::array<Piece, 3> pieces{};
    int count = 0;
    pieces[count++] = {kCoreGlass.data(), static_cast<int>(kCoreGlass.size()), c0, 0, 0};
    const float roll = (1 - fold) * (static_cast<float>((age / 90) % 4) - 1.5f) * 3.f;
    if (g.enemies[1].alive) pieces[count++] = {kShardL.data(), static_cast<int>(kShardL.size()), {g.enemies[1].x + kShard + jit, g.enemies[1].y}, -1, roll};
    if (g.enemies[2].alive) pieces[count++] = {kShardR.data(), static_cast<int>(kShardR.size()), {g.enemies[2].x - kShard + jit, g.enemies[2].y}, 1, -roll};
    const Piece& cp = pieces[0];

    // 1. DESYNC: two ghost cores roll their picture out of sync either side.
    if (cloning) {
        for (float side : {-1.f, 1.f}) {
            const float gx = std::clamp(core.x + side * z.cloneOffset, 64.f, kWidth - 64.f);
            const unsigned col = side < 0 ? kMirror : kCorridor;
            auto outline = kGhostGlass;
            for (auto& p : outline) p = {p.x + gx, p.y + core.y};
            Polygon(cv.At(z::frame), outline, 2.2f, {col, 0.55f, 0.1f});
            const float shift = static_cast<float>((elapsed / 5) % 46);
            for (int i = -4; i <= 4; ++i) {
                const float y = std::fmod(i * 4.6f + shift + 69.f, 46.f) - 23.f;
                const float prof = std::sqrt((std::max)(0.f, 1 - (y / 23.f) * (y / 23.f)));
                cv.At(z::face).Rect({gx, core.y + y}, 96 * prof, 2, {col, 0.5f});
            }
            cv.At(z::halo).Line({core.x + side * 64, core.y}, {gx - side * 64, core.y}, 1.6f, {col, 0.35f});
        }
    }

    // 2. Stitches of current hold the pieces together until they lock on.
    if (fold < 0.98f) for (int k = 1; k < count; ++k) {
        const auto& p = pieces[k];
        const auto& crack = p.side < 0 ? kCrackL : kCrackR;
        const float a = joining ? 0.8f : 0.35f;
        for (int j : {1, 3, 5}) {
            const Point from{cp.off.x + crack[j].x, cp.off.y + crack[j].y}, to{p.off.x + crack[j].x, p.off.y + crack[j].y};
            cv.At(z::halo).Line(from, to, 1.2f, {kMirror, a});
            if (j == 3) {
                const unsigned period = joining ? 380 : 900;
                const float v = static_cast<float>((elapsed + (p.side > 0 ? period / 2 : 0)) % period) / period;
                cv.At(z::beam).Rect(Mix(from, to, v), 4, 4, {kMirror, 0.9f, 0.4f});
            }
        }
    }

    // 3. Hardware under the shards: the sniper's scope, the operator's hopper and shield prongs.
    Point muzzle{core.x, core.y + 35};
    if (g.enemies[1].alive) {
        const auto& w = g.enemies[1];
        const Point m{w.x, w.y + 34};
        const float aimX = s.active() ? s.aim : w.x + 30;
        const float ang = std::atan2(kDeck - m.y, aimX - m.x);
        const Point dir{std::cos(ang), std::sin(ang)};
        const unsigned rc = s.active() ? (s.tracking ? kGold : kDanger) : 0u;
        cv.At(D(0)).Rect({m.x, m.y - 1}, 16, 6, {0, 1, -0.5f});
        Seg(cv.At(D(1)), m, {m.x + dir.x * 18, m.y + dir.y * 18}, 8, {0, 1, -0.8f});
        Seg(cv.At(D(2)), m, {m.x + dir.x * 18, m.y + dir.y * 18}, 4, {0, 1, -0.1f});
        cv.At(D(3)).Turned({m.x + dir.x * 19, m.y + dir.y * 19}, 3.5f, 10, ang + 1.5707963f, {rc, 1, rc ? 0.45f : 0.2f});
        muzzle = {m.x + dir.x * 20, m.y + dir.y * 20};
    }
    if (g.enemies[2].alive) {
        const auto& w = g.enemies[2];
        const Plate pl{cv, {{w.x, w.y}, 1, 0, 1, 1}};
        const std::array<Point, 4> hop{{{-10, 32}, {10, 32}, {6, 43}, {-6, 43}}};
        pl.Fill(D(0), hop, 2, {0, 1, -0.6f});
        pl.Hull(D(1), hop, 1.8f, 0.08f);
        if (b.start && !b.impact && elapsed + 600 >= b.start) {
            const float u = Progress(elapsed + 600 - b.start, 600);
            cv.At(D(2)).Rect({w.x, w.y + 38}, 8 * u, 5, {kGold, 1, 0.3f});
        }
        const bool guard = z.guard > 0;
        for (float sd : {-1.f, 1.f}) {
            cv.At(D(0)).Rect({w.x + sd * 38, w.y + 35}, 3, 7, guard ? Ink{kMirror, 1, 0.3f} : Ink{0, 1, -0.2f});
        }
    }

    // 4. The glass, its rim, then the picture on it: one eye across every piece.
    for (int k = 0; k < count; ++k) {
        GlassCase(cv.At(D(4)), pieces[k], flash);
        GlassHull(cv.At(D(6)), pieces[k], 2.6f, 0.06f, flash);
    }
    const float px = std::clamp((g.ship - core.x) * 0.12f, -28.f, 28.f);
    for (int k = 0; k < count; ++k) GlassPicture(cv.At(D(7)), pieces[k], eye, px, elapsed);

    // 5. Role marks on the shards' glass while they are apart.
    if (fold < 0.6f && !eye.off) {
        if (g.enemies[1].alive) {
            const auto& w = g.enemies[1];
            const unsigned rc = s.active() ? (s.tracking ? kGold : kDanger) : 0u;
            const float r = s.active() && !s.tracking ? 8.f : 11.f;
            const Point o{w.x + std::clamp((s.active() ? s.aim : g.ship) - w.x, -300.f, 300.f) * 0.03f + jit, w.y - 2};
            const float spin = s.tracking ? elapsed * 0.0025f : 0.f;
            const float a = s.active() ? 1.f : 0.35f;
            Arc(cv.At(D(10)), o, r, spin, tau, 8, 1.4f, {rc, a, 0.2f});
            if (cv.Fits(0, 4)) for (int k = 0; k < 4; ++k) {
                const Point d{std::cos(k * 1.5707963f), std::sin(k * 1.5707963f)};
                cv.At(D(10)).Line({o.x + d.x * r * 0.45f, o.y + d.y * r * 0.45f}, {o.x + d.x * (r + 5), o.y + d.y * (r + 5)}, 1.4f, {rc, a, 0.2f});
            }
        }
        if (g.enemies[2].alive) {
            const auto& w = g.enemies[2];
            const bool charging = b.start && !b.impact && elapsed + 600 >= b.start;
            const unsigned hc = b.impact ? kDanger : charging ? kGold : 0u;
            HexEdges(cv.At(D(10)), {w.x + jit, w.y - 2}, 8, 0.5236f, 1.4f, 0.2f, -1, hc, hc ? 1.f : 0.35f);
        }
    }

    // 6. Crack edges glint (blue while the fold is coming); on the snap they flash white.
    const unsigned since = z.merged() ? elapsed - z.mergedAt : 0u;
    const float snap = z.merged() && since >= 430 && since < 620 ? 1.f - (since - 430) / 190.f : 0.f;
    const bool coming = joining && !z.merged();
    const Ink glint{coming ? kMirror : 0u, 0.9f, coming ? 0.3f + 0.4f * blink : 0.45f};
    for (int k = 0; k < count; ++k) {
        const auto& p = pieces[k];
        if (p.side <= 0) PathLine(cv.At(D(11)), kCrackL, p.off, 1.5f, glint);
        if (p.side >= 0) PathLine(cv.At(D(11)), kCrackR, p.off, 1.5f, glint);
    }
    if (snap > 0) {
        PathLine(cv.At(D(12)), kCrackL, cp.off, 4, {0, snap, 1});
        PathLine(cv.At(D(12)), kCrackR, cp.off, 4, {0, snap, 1});
        Flash(cv.At(z::adds), cp.off, 60 * snap, {0, snap, 1});
    }

    // 7. RAGE: sparks jump off the bare cracks and loose bits fall from the edges.
    if (!z.linked() && !stun) {
        if (elapsed % 220 < 110) {
            const unsigned n = elapsed / 220;
            const bool left = Hash(n, 1) > 0.5f;
            const auto& crack = left ? kCrackL : kCrackR;
            const Point v = crack[1 + static_cast<int>(Hash(n, 2) * 4.99f)];
            const Point a{cp.off.x + v.x, cp.off.y + v.y};
            Bolt(cv.At(z::adds), a, {a.x + (left ? -18.f : 18.f), a.y + 6}, 3, 4, 1.2f, kMirror, n, 0.8f, 0.3f, false);
        }
        for (int k = 0; k < 3; ++k) {
            const float ph = static_cast<float>((elapsed + k * 410u) % 1200u) / 1200.f;
            const float sd = k % 2 ? 1.f : -1.f;
            cv.At(z::adds).Rect({cp.off.x + sd * (60 + 6 * ph), cp.off.y + 10 + 70 * ph * ph}, 3, 3, {0, 0.8f * (1 - ph), 0.2f});
        }
    }

    // 8. Status lamp, and the neck port counts the core's volley in.
    cv.At(D(13)).Rect({cp.off.x - 30, cp.off.y - 28}, 5, 4, {0, 1, z.merged() ? 0.9f : z.linked() ? 0.2f : -0.1f});
    if (g.attacker == 0) {
        const float u = Progress(elapsed - g.warningAt, (std::max)(1u, g.nextAttack - g.warningAt));
        for (int k = 0; k < 3; ++k)
            cv.At(D(13)).Rect({cp.off.x - 8 + 8.f * k, cp.off.y + 45}, 4, 4 + 2.f * k, {kGold, u * 3 >= k ? 1.f : 0.25f, 0.4f});
    }

    // 9. Sniper: a dashed trace, then a hard lock, then a beam built from scan rows.
    if (s.active() && g.enemies[1].alive) {
        const Point to{s.aim, kDeck};
        const float lo = (std::max)(0.f, s.aim - s.radius), hi = (std::min)(kWidth, s.aim + s.radius);
        if (s.tracking) {
            const float u = Progress(elapsed - s.start, 490);
            // One sight only: a thin trace with a spark running down it to the floor.
            cv.At(z::zone).Line(muzzle, to, 1.4f, {kGold, 0.55f});
            cv.At(z::zone).Rect(Mix(muzzle, to, static_cast<float>(elapsed % 500) / 500.f), 4, 4, {kGold, 0.9f, 0.4f});
            FloorBrackets(cv.At(z::zone), s.aim, s.radius + 10 * (1 - u), {kGold, 0.9f, 0.2f});
            cv.At(z::zone).Rect({(lo + hi) * 0.5f, kDeck + 20}, hi - lo, 4.5f, {kGold, 1, 0});
        } else if (!s.fired) {
            cv.At(z::zone).Line(muzzle, to, 1.6f, {kDanger, 0.7f});
            FloorBrackets(cv.At(z::zone), s.aim, s.radius, {kDanger, blink, 0.2f});
            cv.At(z::zone).Rect({(lo + hi) * 0.5f, kDeck + 20}, hi - lo, 4.5f, {kDanger, 1, 0});
        } else {
            const float a = 1.f - 0.5f * Progress(elapsed - s.fire, 180);
            const int rows = (std::max)(4, static_cast<int>((kDeck - muzzle.y) / 15.f));
            const float flow = static_cast<float>(elapsed % 120) / 120.f;
            const Canvas beam = cv.At(z::beam);
            if (beam.Fits(rows + 2, 2)) for (int k = 0; k < rows; ++k) {
                const float v = (k + flow) / rows;
                const float hw = 4 + (s.radius - 4) * v;
                const float sh = (Hash(k, elapsed / 60) - 0.5f) * 4.f;
                beam.Rect({muzzle.x + (s.aim - muzzle.x) * v + sh, muzzle.y + (kDeck - muzzle.y) * v}, 2 * hw, 6, {kDanger, a * (0.35f + 0.25f * (k % 2))});
            }
            cv.At(z::core).Line(muzzle, to, 5, {0, a, 1});
            cv.At(z::halo).Rect({(lo + hi) * 0.5f, kDeck - 14}, hi - lo, 60, {kDanger, 0.36f});
            cv.At(z::core).Rect({(lo + hi) * 0.5f, kDeck + 9}, hi - lo, 9, {kDanger, a, 0.6f});
            cv.At(z::zone).Rect({(lo + hi) * 0.5f, kDeck + 20}, hi - lo, 10, {kDanger, 1, 0});
            if (cv.Fits(0, 0, 6)) for (int k = 0; k < 6; ++k) {
                const float u = (k + flow) / 6;
                cv.TextBehind(Mix(muzzle, to, u), ((elapsed / 45 + k * 7) % 5 < 2) ? "0" : "1", {kGold, 0.85f});
            }
        }
    }

    // 10. Bomb: a lobbed bit with a tail of digits; it lands as a tear of shifted rows.
    if (b.impact) {
        const float u = b.progress(elapsed);
        const float lo = (std::max)(0.f, b.target - b.radius), hi = (std::min)(kWidth, b.target + b.radius);
        const unsigned col = u < 0.7f ? kGold : kDanger;
        cv.At(z::zone).Rect({(lo + hi) * 0.5f, kDeck + 20}, hi - lo, u >= 1 ? 10.f : 4.5f, {col, 1, 0});
        FloorBrackets(cv.At(z::zone), b.target, b.radius, {col, u < 1 ? 0.85f : 0.3f, 0.2f});
        const auto at = [&](float v) {
            return Point{b.originX + v * (b.target - b.originX), b.originY + v * (kDeck - b.originY) - 450 * v * (1 - v)};
        };
        if (u < 1) {
            const Point p = at(u);
            if (cv.Fits(0, 0, 4)) for (int k = 1; k <= 4; ++k)
                cv.TextBehind(at((std::max)(0.f, u - k * 0.035f)), k % 2 ? "1" : "0", {kGold, 0.55f - 0.1f * k, 0.2f});
            const float spin = 0.785f + u * 3;
            cv.At(z::shots - 1 / 64.f).Turned(p, 15, 15, spin, {0, 1, -0.6f});
            cv.At(z::shots).Turned(p, 12, 12, spin, {col, 0.9f, u > 0.7f && elapsed % 120 < 60 ? 0.5f : 0.1f});
            cv.At(z::shots + 1 / 64.f).Turned(p, 5.5f, 5.5f, spin, {0, 1, 0.9f});
        } else {
            const float blast = Progress(elapsed - b.impact, kBombBlast);
            cv.At(z::halo).Rect({(lo + hi) * 0.5f, kDeck - 14}, hi - lo, 60, {kDanger, 0.36f * (1 - blast)});
            for (int k = 0; k < 8; ++k) {
                const float y = kDeck - 6 - k * 8.f;
                const float sh = (Hash(k, 7) - 0.5f) * b.radius * 0.7f * (1 - blast);
                const float w = (hi - lo) * (0.55f + 0.45f * Hash(k, 3));
                cv.At(z::core).Rect({(lo + hi) * 0.5f + sh, y}, w, 4.5f, {k % 3 ? kGold : 0u, (1 - blast) * (1 - k / 10.f), 0.4f});
            }
            cv.At(z::core + z::under).Rect({(lo + hi) * 0.5f, kDeck + 4}, hi - lo, 7, {0, 1 - blast, 1});
        }
    }

    // 11. The operator's shield: one segment per block left; a hit ripples along it.
    if (z.guard) {
        const int segs = GuardHealth(g.level);
        const float w = kGuardHalf * 2 / segs;
        const bool hit = elapsed < z.blockUntil;
        const float t = hit ? 1.f - (z.blockUntil - elapsed) / 90.f : 1.f;
        for (int k = 0; k < segs; ++k) {
            const bool on = k < z.guard;
            const float rip = hit ? std::sin(k * 0.9f - elapsed * 0.05f) * 2.f * (1 - t) : 0.f;
            cv.At(z::adds).Rect({z.guardX - kGuardHalf + (k + 0.5f) * w, kGuardY + rip}, w - 2, 8,
                                on ? Ink{kMirror, 0.75f, k == z.guard - 1 && hit ? 0.7f : 0.05f} : Ink{kMirror, 0.18f});
        }
        for (float sd : {-1.f, 1.f}) cv.At(z::addsTop).Rect({z.guardX + sd * (kGuardHalf + 2), kGuardY}, 4, 18, {kMirror, 1, 0.2f});
    }
}

// The arena is the screen: a hum bar rolls down it, the bezel corners frame it and a signal
// readout in the corner says how many pieces are in sync.
inline void GlitchFx(Canvas c, const Game& g, unsigned elapsed)
{
    const auto& z = g.glitch;
    const unsigned age = elapsed - g.waveAt;
    const Canvas deep = c.At(.625f), bg = c.At(.75f);
    const float span = kDeck - kHudY + 60;
    const float y = kHudY - 30 + std::fmod(age / (z.merged() ? 6.f : 24.f), span);
    if (deep.Fits(2, 0)) {
        deep.Rect({kWidth / 2, y}, kWidth, 26, {0, .035f});
        deep.Rect({kWidth / 2, y + 12}, kWidth, 2, {0, .05f});
    }
    if (bg.Fits(0, 8)) Brackets(bg, {kWidth / 2, (kHudY + kDeck) * 0.5f + 8}, kWidth - 28, kDeck - kHudY + 6, 34, 2, {0, .12f});
    const int sync = 1 + int(g.enemies[1].alive) + int(g.enemies[2].alive);
    char line[16];
    std::snprintf(line, sizeof line, "SYNC %d/3", z.linked() ? sync : 1);
    const bool lost = z.stunned(elapsed) || !z.linked();
    const char* state = z.stunned(elapsed) ? "NO SIGNAL" : z.merged() ? "LOCKED" : z.cloning(elapsed) ? "ECHO x3"
                      : !z.linked() ? "SYNC LOST" : "CH 03";
    if (bg.Fits(0, 0, 2)) {
        bg.TextBehind({84, 104}, line, {0, .12f});
        bg.TextBehind({84, 130}, state, {lost ? kDanger : 0u, z.stunned(elapsed) ? .3f : .12f});
    }
    // Vertical hold at the right edge: one notch slips while the picture is broken.
    for (int k = 0; k < 10 && bg.Fits(1, 0); ++k) {
        const float slip = (z.stunned(elapsed) || elapsed < z.breakUntil) && k == static_cast<int>(age / 60 % 10) ? 9.f : 0.f;
        bg.Rect({kWidth - 22 - slip, kHudY + 70 + k * 46.f}, k % 5 ? 6.f : 11.f, 2, {0, .1f});
    }
}

} // namespace art
} // namespace sector
