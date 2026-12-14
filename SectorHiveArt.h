#pragma once
#include "SectorGlitchArt.h"

// HIVE «Соты»: a comb of seven cells hung from a mast. The six outer cells are bays: they show
// which drones the next launch puts out and how many, open 400 ms before it, and the comb turns
// one cell after it like a revolver. Drones are ink; gold means charge, red only a diving tip.
// Everything here reads the simulation and the clock; nothing advances gameplay.
namespace sector {
namespace art {

inline const char* HiveMoveName(int phase)
{
    constexpr const char* names[] = {"FIREWALL", "HEX", "HORNET", "RELAY", "SWARM"};
    return names[phase % 5];
}

// The comb's clock: which launch is loaded, how full the bays are, how far open, the turn.
struct CombState {
    int next = 0, count = 0;
    float load = 1, open = 0, turn = 1, shot = 0;
};

inline CombState Comb(const Game& g, unsigned elapsed)
{
    CombState s;
    s.next = g.hive.cycle % 5;
    s.count = HiveAmmo(g, s.next);
    if (g.specialAt && g.specialAt >= g.waveAt && elapsed >= g.specialAt) {
        const unsigned since = elapsed - g.specialAt;
        s.turn = Back(Progress(since > 80 ? since - 80 : 0, 320));
        s.load = Smooth(Progress(since > 700 ? since - 700 : 0, 900));
        s.shot = since < 160 ? 1.f - since / 160.f : 0.f;
    }
    if (elapsed + 400 >= g.nextSpecial) {
        s.open = Smooth(Progress(elapsed + 400 - g.nextSpecial, 380));
        s.load = 1;
    }
    return s;
}

// The drone a bay holds, drawn small: what the next launch is.
inline void DroneIcon(Canvas c, int type, Point p, Ink ink)
{
    switch (type) {
    case 0:
        c.Rect({p.x - 4, p.y}, 2, 9, ink);
        c.Rect({p.x + 4, p.y}, 2, 9, ink);
        c.Rect(p, 6, 2, ink);
        break;
    case 1:
        HexFill(c, p, 5, 0.5236f, ink);
        c.At(c.depth + 1 / 128.f).Rect(p, 3, 3, {0, 1, -0.9f});
        break;
    case 2:
        Seg(c, {p.x - 4.5f, p.y - 3}, {p.x, p.y + 3.5f}, 1.8f, ink);
        Seg(c, {p.x + 4.5f, p.y - 3}, {p.x, p.y + 3.5f}, 1.8f, ink);
        break;
    case 3:
        Seg(c, {p.x, p.y - 4.5f}, {p.x + 4.6f, p.y + 3.4f}, 1.5f, ink);
        Seg(c, {p.x + 4.6f, p.y + 3.4f}, {p.x - 4.6f, p.y + 3.4f}, 1.5f, ink);
        Seg(c, {p.x - 4.6f, p.y + 3.4f}, {p.x, p.y - 4.5f}, 1.5f, ink);
        break;
    default:
        Seg(c, {p.x - 5, p.y + 2.5f}, {p.x - 2.4f, p.y - 2}, 1.8f, ink);
        Seg(c, {p.x - 2.4f, p.y - 2}, {p.x + 2.4f, p.y - 2}, 1.8f, ink);
        Seg(c, {p.x + 2.4f, p.y - 2}, {p.x + 5, p.y + 2.5f}, 1.8f, ink);
    }
}

template<class Text>
void DrawHive(Canvas cv, const Game& g, unsigned elapsed, Text text)
{
    const auto& h = g.hive;
    const auto& core = g.enemies[0];
    const unsigned age = elapsed - g.waveAt;
    const bool angry = g.hull * 2 <= g.maxHull;
    const float flash = elapsed < g.flashUntil ? 0.95f : -1.f;
    const CombState cs = Comb(g, elapsed);
    const float jx = angry ? (Hash(elapsed / 40, 7) - 0.5f) * 2.2f : 0.f;
    const Point o{core.x + jx, core.y};
    const auto D = [](float k) { return z::backing + k / 32.f; };
    const auto at = [&](float x, float y) { return Point{o.x + x, o.y + y}; };

    if (cs.open > 0) text(605, 19, HiveMoveName(cs.next), 1);
    else if (cs.load < 1) text(605, 19, "RELOAD", 1);

    // 1. Mast, cap, side jets and the port under the comb.
    cv.At(D(0)).Line(at(0, -44), at(0, -62), 3, {0, 1, -0.35f});
    cv.At(D(0)).Rect(at(0, -63), 12, 3, {0, 1, -0.2f});
    cv.At(D(0)).Rect(at(0, -45.2f), 46, 3.8f, {0, 1, -0.6f});
    cv.At(D(0)).Rect(at(0, -41.6f), 55, 3.6f, {0, 1, -0.6f});
    {
        const Canvas rim = cv.At(D(1));
        Seg(rim, at(-22, -47), at(22, -47), 2.5f, {0, 1, (std::max)(0.42f, flash)});
        for (float s : {-1.f, 1.f}) Seg(rim.At(D(1) + 1 / 1024.f), at(s * 22, -47), at(s * 29, -40), 2.5f, {0, 1, (std::max)(0.3f, flash)});
        rim.At(D(1) + 2 / 1024.f).Rect(at(0, -45), 38, 1.2f, {0, 1, 0.62f});
    }
    for (float s : {-1.f, 1.f}) {
        cv.At(D(0)).Rect(at(s * 47, 4), 9.6f, 15.6f, {0, 1, (std::max)(0.02f, flash)});
        cv.At(D(0) + 1 / 64.f).Rect(at(s * 47, 4), 7, 13, {0, 1, -0.7f});
        cv.At(D(0)).Line(at(s * 47, 11), at(s * 47, 15 + 4 * Hash(elapsed / 50, s > 0 ? 3 : 4)), 3, {0, 0.35f, 0.2f});
        Seg(cv.At(D(0)), at(s * 40, 0), at(s * 44, 2), 2, {0, 1, -0.2f});
    }
    cv.At(D(0)).Rect(at(0, 42.5f), 20, 9, {0, 1, (std::max)(0.05f, flash)});
    cv.At(D(0) + 1 / 64.f).Rect(at(0, 42.5f), 15, 5.6f, {0, 1, -0.65f});

    // 2. The six bays. The comb is drawn one cell back while it turns after a launch.
    const float rot = (cs.turn - 1.f) * 1.0471976f;
    for (int k = 0; k < 6; ++k) {
        const float a = k * 1.0471976f + rot;
        const Point p{o.x + kHiveBay * std::cos(a), o.y + kHiveBay * std::sin(a)};
        int slot = -1;
        for (int s = 0; s < cs.count; ++s) if (HiveBayOf(g, cs.next, s) == k) { slot = s; break; }
        const bool has = slot >= 0;
        const float load = has ? std::clamp(cs.load * 1.4f - slot * 0.08f, 0.f, 1.f) : 0.f;
        const bool glow = has && cs.open > 0;
        HexFill(cv.At(D(2)), p, kHiveCell, rot, {0, 1, -0.74f});
        HexEdges(cv.At(D(3)), p, kHiveCell, rot, 2.4f, 0.04f, flash);
        // An empty bay is deep; a loaded one glows faintly behind its drone.
        HexFill(cv.At(D(4)), p, kHiveCell - 4.5f, rot, has && load >= 1 ? Ink{glow ? kGold : 0u, 1, glow ? -0.55f : -0.8f} : Ink{0, 1, -0.96f});
        if (has && load > 0) {
            if (load < 1) {
                // The bay fills from the bottom; a bright meniscus marks the level.
                const float bottom = p.y + 7, level = bottom - 17 * load;
                cv.At(D(5)).Rect({p.x, (bottom + level) * 0.5f}, 15, bottom - level, {0, 1, -0.8f});
                cv.At(D(5) + 1 / 128.f).Rect({p.x, level}, 15, 1.3f, {0, 0.9f, -0.05f});
            }
        }
        // A shutter of three tabs closes a loaded bay; it draws back as the bay opens.
        const float closed = has ? 1.f - cs.open : 0.f;
        if (closed > 0.02f && cv.Fits(0, 3)) for (int v = 0; v < 6; v += 2) {
            const Point q = HexPoint(p, kHiveCell - 4.5f, rot, v);
            cv.At(D(6)).Line(q, Mix(q, p, 0.3f), 2.2f, {0, closed, -0.3f});
        }
        if (has && load >= 1) DroneIcon(cv.At(D(7)), cs.next, p, {glow ? kGold : 0u, 1, glow ? 0.2f + 0.5f * cs.open : 0.12f});
        // Low hull: two cells crack. They turn with the comb, so they keep their place in it.
        const int id = ((k - h.cycle) % 6 + 6) % 6;
        if (angry && (id == 1 || id == 4)) {
            const Canvas crack = cv.At(D(8));
            Seg(crack, {p.x - 8, p.y - 9}, {p.x - 2, p.y - 2}, 1.3f, {0, 1, 0.55f});
            Seg(crack, {p.x - 2, p.y - 2}, {p.x - 5, p.y + 3}, 1.3f, {0, 1, 0.55f});
            Seg(crack, {p.x - 5, p.y + 3}, {p.x + 3, p.y + 10}, 1.3f, {0, 1, 0.55f});
        }
    }

    // 3. The eye: a faceted lens; its pupil tightens while the bays open and flares on launch.
    HexFill(cv.At(D(9)), o, 17, 0, {0, 1, -0.58f});
    HexEdges(cv.At(D(10)), o, 17, 0, 3, 0.14f, flash);
    HexFill(cv.At(D(11)), o, 11.5f, 0, {0, 1, -0.95f});
    HexEdges(cv.At(D(12)), o, 11.5f, 0, 1.3f, -0.25f);
    for (int k = 0; k < 3; ++k) {
        const float a = -1.5707963f + k * 2.0943951f;
        cv.At(D(13)).Line(o, {o.x + std::cos(a) * 10.5f, o.y + std::sin(a) * 10.5f}, 1, {0, 0.35f, -0.2f});
    }
    const float lk = std::clamp((g.ship - core.x) * 0.06f, -5.f, 5.f);
    float pr = 4.2f, lit = 0.45f;
    if (cs.open > 0) pr = 4.5f - 2.1f * cs.open, lit = 0.65f + 0.35f * cs.open;
    if (cs.shot > 0) pr = 5.5f, lit = 1;
    if (angry) lit = 0.35f + 0.35f * std::sin(elapsed * 0.014f);
    if (age % 3300 < 100 && cs.open == 0) {
        cv.At(D(15)).Line(at(-8, 0), at(8, 0), 2, {0, 1, 0.4f});
    } else {
        HexFill(cv.At(D(14)), at(lk, 0), pr + 2.5f, 0, {0, 0.3f, 0.2f});
        HexFill(cv.At(D(15)), at(lk, 0), pr, 0, {0, 1, lit});
        cv.At(D(16)).Rect(at(lk - pr * 0.3f, -pr * 0.35f), 1.6f, 1.6f, {0, 1, 1});
    }
    if (angry) {
        Seg(cv.At(D(16)), at(3, -11), at(1, -3), 1.2f, {0, 1, 0.6f});
        Seg(cv.At(D(16)), at(1, -3), at(4, 2), 1.2f, {0, 1, 0.6f});
        Seg(cv.At(D(16)), at(4, 2), at(2, 10), 1.2f, {0, 1, 0.6f});
        for (int k = 0; k < 3; ++k) {
            const float ph = static_cast<float>((elapsed + k * 370u) % 1100u) / 1100.f;
            cv.At(D(0)).Rect(at(k == 0 ? -14.f : k == 1 ? 14.f : 0.f, 48 + 60 * ph * ph), 2.4f, 4, {0, 0.7f * (1 - ph), 0.2f});
        }
    }

    // 4. Launch: the bays the drones just left flash.
    if (cs.shot > 0) {
        const int last = (h.cycle + 4) % 5;
        const int n = HiveAmmo(g, last);
        for (int i = 0; i < n; ++i) {
            const int bay = last == 0 ? ((i ? g.hand : -g.hand) > 0 ? 1 : 2) : kHiveBayOrder[i % 6];
            Flash(cv.At(z::adds), at(HiveBayX(bay), HiveBayY(bay)), 14 * cs.shot, {kGold, 1, 0.6f});
        }
    }
}

// HIVE's drones. Ink bodies; gold is charge, red only a diving tip.
inline void HiveAdds(Canvas cv, const Game& g, unsigned elapsed)
{
    const auto& h = g.hive;
    const auto& core = g.enemies[0];
    const float blink = elapsed % 160 < 80 ? 1.f : 0.45f;
    const float A = z::adds;

    // Firewall: a flat-top hex between two prongs; the muzzle turns gold on the lock.
    for (const auto& w : g.walls) {
        if (!w.alive) continue;
        const Point p{w.x, w.y};
        const unsigned wage = elapsed - w.born;
        const bool aiming = w.locked && !w.fired;
        if (!w.locked && wage > 150) Dashed(cv.At(z::zone), {p.x, p.y + 14}, {g.ship, kDeck}, 6, 1.3f, {0, 0.3f});
        if (aiming) {
            const bool two = g.level >= 2 || g.hull * 2 <= g.maxHull;
            for (float off : {-44.f, 0.f, 44.f}) {
                if ((off == 0) == two) continue;
                const float tx = std::clamp(w.lock + off, 0.f, kWidth);
                Dashed(cv.At(z::zone), {p.x, p.y + 14}, {tx, kDeck}, 8, 1.6f, {kGold, 0.75f}, elapsed / 400.f);
                cv.At(z::zone).Rect({tx, kDeck + 22}, 24, 3.5f, {kGold, blink, 0.2f});
            }
        }
        for (float s : {-1.f, 1.f}) {
            cv.At(A).Rect({p.x + s * 17, p.y}, 7, 22, {0, 1, 0.04f});
            cv.At(A + 1 / 64.f).Rect({p.x + s * 17, p.y}, 5, 20, {0, 1, -0.62f});
        }
        HexFill(cv.At(A + 2 / 64.f), p, 13, 0.5236f, {0, 1, -0.76f});
        HexEdges(cv.At(A + 3 / 64.f), p, 13, 0.5236f, 2.2f, 0.08f);
        for (int k = -1; k <= 1; ++k) cv.At(A + 4 / 64.f).Rect({p.x + k * 5.f, p.y}, 1.4f, 12, {0, 1, -0.42f});
        cv.At(z::addsCore).Rect({p.x, p.y + 12.5f}, 7, 5, aiming ? Ink{kGold, 1, 0.5f} : Ink{0, 1, -0.1f});
        cv.At(z::addsCore).Rect(p, 5, 5, {0, 1, 0.5f});
    }

    // Hex Cluster: the six rim edges are the fuse and burn out one by one; when hot, needles
    // show the exact six directions of the burst (30 + k * 60 degrees).
    for (const auto& pod : h.pods) {
        if (!pod.alive) continue;
        const Point p{pod.x, pod.y};
        const unsigned life = (std::max)(1u, pod.burstAt - pod.born);
        const float fuse = pod.burstAt > elapsed ? std::clamp(static_cast<float>(pod.burstAt - elapsed) / life, 0.f, 1.f) : 0.f;
        const bool hot = elapsed + 450 >= pod.burstAt;
        HexFill(cv.At(A), p, 13, 0.5236f, {0, 1, -0.8f});
        for (int k = 0; k < 6; ++k) {
            const float lit = fuse * 6 - k;
            const Ink ink = lit >= 1 ? Ink{0, 1, 0.08f} : lit > 0 ? Ink{kGold, 1, 0.25f + 0.45f * lit} : Ink{0, 1, -0.6f};
            const Point a = HexPoint(p, 13, 0.5236f, k), b = HexPoint(p, 13, 0.5236f, k + 1);
            cv.At(A + 1 / 64.f + k / 1024.f).Line(a, b, 2.4f, ink);
        }
        cv.At(z::addsCore).Rect(p, 6, 6, hot ? Ink{kGold, 1, blink > 0.5f ? 0.85f : 0.55f} : Ink{0, 1, 0.3f});
        if (hot) for (int k = 0; k < 6; ++k) {
            const float a = 0.523599f + k * 1.047198f;
            const Point d{std::cos(a), std::sin(a)};
            cv.At(A - 1 / 64.f).Line({p.x + d.x * 14, p.y + d.y * 14}, {p.x + d.x * 26, p.y + d.y * 26}, 1.6f, {kDanger, 0.85f * blink, 0.15f});
        }
    }

    // Hornet Dive: buzzing wings; it turns its nose to the ship and arms gold, then dives
    // with a red tip and a trail of chevrons.
    for (const auto& ho : h.hornets) {
        if (!ho.alive) continue;
        const bool arm = !ho.diving && elapsed + 320 >= ho.diveAt;
        const float target = ho.diving ? ho.targetX : g.ship;
        const float ang = arm || ho.diving ? -std::atan2(target - ho.x, (std::max)(20.f, kDeck - ho.y)) * 0.6f : 0.f;
        if (arm) Dashed(cv.At(z::zone), {ho.x, ho.y + 12}, {g.ship, kDeck}, 7, 1.4f, {kGold, 0.55f});
        const Plate pl{cv, {{ho.x, ho.y}, std::cos(ang), std::sin(ang), 1, 1}};
        if (ho.diving) for (int k = 1; k <= 3; ++k) {
            const float yy = -k * 10.f;
            const Ink trail{0, 0.42f - 0.12f * k};
            pl.Edge(A - 1 / 64.f, {-6, yy - 4}, {0, yy + 5}, 2, trail, true);
            pl.Edge(A - 1 / 64.f, {0, yy + 5}, {6, yy - 4}, 2, trail, true);
        }
        const bool up = (elapsed / 34) % 2;
        for (float s : {-1.f, 1.f}) {
            pl.Edge(A, {s * 3, -3}, {s * 14, up ? -11.f : -5.f}, 1.7f, {0, 0.55f, 0.25f}, true);
            pl.Edge(A, {s * 3, -3}, {s * 13, up ? -5.f : -11.f}, 1.2f, {0, 0.16f}, true);
        }
        const std::array<Point, 3> body{{{0, 11}, {7, -4}, {-7, -4}}};
        pl.Fill(A + 1 / 64.f, body, 3, {0, 1, -0.72f});
        pl.Hull(A + 2 / 64.f, body, 2, 0.1f);
        pl.Edge(A + 3 / 64.f, {0, -4}, {0, 6}, 1.3f, {0, 1, -0.42f});
        pl.Box(z::addsCore, {0, 11.5f}, 3.4f, 3.4f, {ho.diving ? kDanger : arm ? kGold : 0u, 1, 0.5f});
    }

    // Relay Net: tripods; the gold link charges from both ends and the volley fires when
    // the two halves meet in the middle.
    const Relay* prev = nullptr;
    for (const auto& r : h.relays) {
        if (!r.alive) continue;
        const float charge = r.fired ? 1.f : Progress(elapsed - r.born, (std::max)(1u, r.fireAt - r.born));
        if (prev) {
            const Point a{prev->x, prev->y}, b{r.x, r.y};
            const float m = 0.5f * Smooth(charge);
            cv.At(A - 2 / 64.f).Line(a, b, 1.4f, {0, 0.3f});
            cv.At(A - 1 / 64.f).Line(a, Mix(a, b, m), 2.4f, {kGold, 0.85f, 0.25f});
            cv.At(A - 1 / 64.f).Line(b, Mix(b, a, m), 2.4f, {kGold, 0.85f, 0.25f});
            if (r.fired && elapsed < r.fireAt + 200) cv.At(A).Line(a, b, 3.5f, {0, 1.f - (elapsed - r.fireAt) / 200.f, 1});
        }
        prev = &r;
        const Point p{r.x, r.y};
        cv.At(A).Line({p.x, p.y - 11}, {p.x, p.y - 20}, 1.6f, {0, 1, 0.04f});
        cv.At(A).Rect({p.x, p.y - 21}, 3, 3, {charge > 0 ? kGold : 0u, 1, 0.6f});
        const Plate pl{cv, {p, 1, 0, 1, 1}};
        const std::array<Point, 3> tri{{{0, -11}, {11, 8}, {-11, 8}}};
        pl.Fill(A + 1 / 64.f, tri, 4, {0, 1, -0.76f});
        pl.Hull(A + 2 / 64.f, tri, 2.2f, 0.08f);
        cv.At(z::addsCore).Rect({p.x, p.y + 1.5f}, 5, 5, {kGold, 1, -0.4f + 1.f * charge});
    }

    // Swarm Ring: curved plates facing out; the next to peel off blinks gold, a diver turns red.
    const Orbiter* nextOut = nullptr;
    for (const auto& ob : h.orbiters) if (ob.alive && !ob.diving) { nextOut = &ob; break; }
    const bool soon = elapsed + 300 >= h.nextPeel;
    for (const auto& ob : h.orbiters) {
        if (!ob.alive) continue;
        const float face = ob.diving ? std::atan2(ob.dy, ob.dx) : std::atan2(ob.y - core.y, ob.x - core.x);
        const Point f{std::cos(face), std::sin(face)};
        if (!ob.diving) Dashed(cv.At(z::halo), Mix({core.x, core.y}, {ob.x, ob.y}, 0.5f), {ob.x, ob.y}, 3, 1.1f, {0, 0.28f}, elapsed / 300.f);
        std::array<Point, 5> arc{};
        for (int k = -2; k <= 2; ++k) {
            const float b = face + k * 0.34f;
            arc[k + 2] = {ob.x + std::cos(b) * 11 - f.x * 5, ob.y + std::sin(b) * 11 - f.y * 5};
        }
        for (int k = 1; k < 5; ++k) {
            Seg(cv.At(A), arc[k - 1], arc[k], 6.5f, {0, 1, -0.72f});
            cv.At(A + 1 / 64.f).Line(arc[k - 1], arc[k], 2.4f, {0, 1, 0.12f});
        }
        const bool isNext = &ob == nextOut && soon;
        cv.At(z::addsCore).Rect({ob.x - f.x * 3, ob.y - f.y * 3}, 5, 5,
                                {ob.diving ? kDanger : isNext ? kGold : 0u, 1, isNext && blink > 0.5f ? 0.9f : 0.4f});
    }
}

// A sting: HIVE's round. A turned diamond with a short trail behind it.
inline void Sting(Canvas c, Point p, Point v)
{
    const float a = std::atan2(v.y, v.x);
    const Point d{std::cos(a), std::sin(a)};
    c.At(c.depth - 1 / 64.f).Line({p.x - d.x * 15, p.y - d.y * 15}, p, 2.2f, {kDanger, 0.3f});
    c.Turned(p, 8, 8, a + 0.785398f, {kDanger, 1, 0.1f});
}

// The arena as the inside of the hive: comb at both edges, a bay readout and a floor of cells.
inline void HiveFx(Canvas c, const Game& g, unsigned elapsed)
{
    const unsigned age = elapsed - g.waveAt;
    const CombState cs = Comb(g, elapsed);
    const Canvas bg = c.At(.75f);
    // Three sides per cell: neighbouring cells close the lattice.
    // The backdrop gives way first: it leaves room in the beam pool for anything drawn later.
    for (int side = 0; side < 2; ++side) for (int row = 0; row < 6; ++row) for (int col = 0; col < 2; ++col) {
        if (!bg.Fits(0, 40)) break;
        const float off = col * 27.7f + (row % 2) * 13.86f;
        const Point p{side ? kWidth - 20 - off : 20 + off, kHudY + 62 + row * 24.f};
        const float a = .05f + .05f * Pulse(age + row * 180u + col * 90u + side * 700u, 2600);
        for (int e = side ? 3 : 0; e < (side ? 6 : 3); ++e) bg.Line(HexPoint(p, 16, 0, e), HexPoint(p, 16, 0, e + 1), 1.2f, {0, a});
    }
    char line[24];
    if (cs.load < 1) std::snprintf(line, sizeof line, "BAYS --/6");
    else std::snprintf(line, sizeof line, "BAYS %d/6", cs.count);
    if (bg.Fits(0, 0, 2)) {
        bg.TextBehind({128, 104}, line, {0, .12f});
        bg.TextBehind({128, 130}, cs.load < 1 ? "LOADING" : HiveMoveName(cs.next),
                      {cs.open > 0 ? kGold : 0u, cs.open > 0 ? (elapsed % 300 < 150 ? .34f : .16f) : .12f});
    }
    // A floor of half cells under the deck.
    for (int i = 0; i < 20 && bg.Fits(1, 0); ++i)
        bg.Turned({23.f + i * 46.f, kDeck + 33}, 7, 7, 0.785398f, {0, i % 5 ? .07f : .12f});
}

} // namespace art
} // namespace sector
