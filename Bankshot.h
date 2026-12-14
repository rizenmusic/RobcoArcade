#pragma once
#include "Arcade.h"
#include "ArcadeInput.h"
#include "ArcadeFeedback.h"
#include <cstdio>
#include <cstring>

namespace bankshot {
using arcade::Point;
constexpr float left = 18, right = 647, top = 55, bottom = 424;
constexpr Point origin{332.5f, 409};
constexpr float speed = 1.16f; // pixels/ms
constexpr float blastRadius = 112.f;
constexpr float luckBlastRadius = 92.f;

inline Point operator+(Point a, Point b) {
    return {a.x + b.x, a.y + b.y};
}
inline Point operator-(Point a, Point b) {
    return {a.x - b.x, a.y - b.y};
}
inline Point operator*(Point a, float k) {
    return {a.x * k, a.y * k};
}
inline float Dot(Point a, Point b) {
    return a.x * b.x + a.y * b.y;
}
inline float Distance(Point a, Point b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}
inline Point Direction(Point p) {
    Point v = p - origin;
    v.y = (std::min)(v.y, -1.f);
    return v * (1.f / std::hypot(v.x, v.y));
}

struct Special {
    int perception = 5;
    int intelligence = 5;
    int luck = 5;
};

struct Segment {
    Point a{}, dir{};
    float start = 0, end = 0;
    Point At(float distance) const { return a + dir * (distance - start); }
};

using Path = std::array<Segment, 7>; // Up to 6 reflections (INT 9-10 gives +1).

inline Path Trace(Point dir, int segments = 6) {
    Path path{};
    segments = std::clamp(segments, 1, int(path.size()));
    float from = 0;
    Point p = origin;
    for (int i = 0; i < segments; ++i) {
        auto& line = path[i];
        const float tx = std::abs(dir.x) < .000001f ? 1.e8f : ((dir.x > 0 ? right : left) - p.x) / dir.x;
        const float ty = std::abs(dir.y) < .000001f ? 1.e8f : ((dir.y > 0 ? bottom : top) - p.y) / dir.y;
        line = {p, dir, from, from + (std::min)(tx, ty)};
        from = line.end;
        p = line.At(from);
        if (tx <= ty + .001f) {
            p.x = dir.x > 0 ? right : left;
            dir.x = -dir.x;
        }
        if (ty <= tx + .001f) {
            p.y = dir.y > 0 ? bottom : top;
            dir.y = -dir.y;
        }
    }
    for (int i = segments; i < int(path.size()); ++i)
        path[i] = {p, dir, from, from};
    return path;
}

struct Node {
    Point pos{};
    bool reactor = false, gone = false, armed = false;
    unsigned at = 0;
};

struct Popup {
    Point pos{};
    unsigned at = 0;
    unsigned rgb = 0;
    std::array<char, 16> text{};
    bool on = false;
};

struct Bounce {
    Point pos{};
    unsigned at = 0;
    bool vertical = false;
    bool on = false;
};

constexpr int ShotsPerRoom(int level) { return level >= 3 ? 2 : 3; }

struct Game {
    int level = 0, room = 1, shots = 0, count = 0, leftAlive = 0, combo = 0, winner = 0;
    int segments = 6;
    Special stats{};
    unsigned now = 0, since = 0, fired = 0, blastAt = 0;
    bool flying = false, cleared = false, explosive = false, blastActive = false;
    float travel = 0;
    Point aim{332.5f, 165};
    Point blastPos{};
    Path path{};
    std::array<Node, 10> nodes{};
    std::array<Popup, 6> popups{};
    std::array<Bounce, 6> bounces{};
    arcade::Sparks<44> sparks;
    arcade::Feedback feedback;

    float Radius() const { return 23.f - 1.5f * level; }
    int MaxSegments() const { return stats.intelligence >= 9 ? 7 : 6; }
    float RicochetPreviewLen() const {
        if (stats.perception >= 10) return 220.f;
        if (stats.perception >= 9) return 96.f;
        return 0.f;
    }
    int ExplosiveChance() const {
        if (stats.luck >= 10) return 20;
        if (stats.luck >= 9) return 10;
        return 0;
    }
    float PathEnd() const { return path[std::clamp(segments, 1, int(path.size())) - 1].end; }
    bool ChainPending() const {
        for (const auto& n : nodes)
            if (n.armed) return true;
        return false;
    }
    void AddPopup(Point pos, const char* label, unsigned rgb = 0) {
        std::size_t slot = 0;
        for (std::size_t i = 0; i < popups.size(); ++i) {
            if (!popups[i].on || now - popups[i].at >= 750u) {
                slot = i;
                break;
            }
            if (popups[i].at < popups[slot].at) slot = i;
        }
        auto& p = popups[slot];
        p.pos = pos;
        p.at = now;
        p.rgb = rgb;
        p.on = true;
        p.text.fill('\0');
        for (std::size_t i = 0; i + 1 < p.text.size() && label[i]; ++i) p.text[i] = label[i];
    }
    void AddBounce(Point pos, bool vertical) {
        std::size_t slot = 0;
        for (std::size_t i = 0; i < bounces.size(); ++i) {
            if (!bounces[i].on || now - bounces[i].at >= 320u) {
                slot = i;
                break;
            }
            if (bounces[i].at < bounces[slot].at) slot = i;
        }
        bounces[slot] = {pos, now, vertical, true};
    }
};

inline bool Free(const Game& g, Point p) {
    if (p.x < left + 28 || p.x > right - 28 || p.y < top + 28 || p.y > bottom - 28 || Distance(p, origin) < 85)
        return false;
    for (int i = 0; i < g.count; ++i)
        if (Distance(p, g.nodes[i].pos) < 61) return false;
    return true;
}

// Place targets along actual reflected trajectories. Each fan has an
// unobstructed first node that can serve as a sight, even on a gamepad.
using Sights = std::array<Point, 3>;
template <class Random> void Room(Game& g, Random& random, Sights* witness = nullptr) {
    g.nodes = {};
    g.popups = {};
    g.bounces = {};
    g.count = g.combo = 0;
    g.cleared = g.flying = g.explosive = g.blastActive = false;
    g.sparks = {};
    g.segments = g.MaxSegments();
    g.shots = ShotsPerRoom(g.level);
    const int fans = g.room == 1 && g.level <= 1 ? 1 : g.room == 3 && g.level == 2 ? 3 : 2;
    const float side = random(2) ? 1.f : -1.f;
    std::array<Path, 3> paths{};
    for (int j = 0; j < fans; ++j) {
        float slope = arcade::Uniform(random, .48f, 1.72f) * side * (j == 0 ? 1.f : -1.f);
        if (j == 2) slope = 0;
        const float reach = arcade::Uniform(random, 172.f, 279.f);
        const Point sight = origin + Direction({origin.x + slope * 100, origin.y - 100}) * reach;
        paths[j] = Trace(Direction(sight), 6);
        g.nodes[g.count++] = {sight};
        if (witness) (*witness)[j] = sight;
    }
    const int extra = 1 + (g.room >= 2) + (g.level >= 3 || fans == 1);
    for (int k = 0; k < extra; ++k) {
        for (int j = 0; j < fans; ++j) {
            for (int probe = 0; probe < 70; ++probe) {
                const auto& s = paths[j][1 + (k + probe / 14) % 5];
                const Point p = s.At(s.start + (.12f + .76f * ((probe * 5) % 14) / 13.f) * (s.end - s.start));
                if (!Free(g, p)) continue;
                g.nodes[g.count++] = {p};
                break;
            }
        }
    }
    if (g.level >= 3) {
        // Two fans with at most three extra nodes and one satellite
        // each fit the ten slots. Three fans only occur without reactors.
        // A reactor also clears its marked satellite by a delayed chain.
        const int targets = g.count;
        for (int j = 0; j < fans; ++j) {
            // Teach the red link in room one. In later rooms put reactors
            // beyond a bank, so firing directly at red is not always best.
            const int i = g.room == 1 || (g.room == 2 && j == 0) ? j : (std::min)(targets - 1, fans + j);
            if (g.nodes[i].reactor) continue;
            for (int k = 0; k < 12; ++k) {
                const float a = (k + g.room) * .523599f;
                const Point p = g.nodes[i].pos + Point{std::cos(a), std::sin(a)} * 83.f;
                if (!Free(g, p)) continue;
                g.nodes[i].reactor = true;
                g.nodes[g.count++] = {p};
                break;
            }
        }
    }
    g.leftAlive = g.count;
    g.feedback.Sound(arcade::sfx::wave);
}

template <class Random>
Game Start(unsigned now, int level, Random&& random, Sights* witness = nullptr, Special stats = {}) {
    Game g;
    g.now = g.since = now;
    g.level = std::clamp(level, 0, 4);
    g.stats = stats;
    g.segments = g.MaxSegments();
    Room(g, random, witness);
    return g;
}

inline int LockedNode(const Game& g) {
    for (int i = 0; i < g.count; ++i) {
        const auto& n = g.nodes[i];
        if (!n.gone && Distance(n.pos, g.aim) <= g.Radius()) return i;
    }
    return -1;
}

// Centre a shot when the reticle is placed directly over a live node.
// The preview and the shot must use exactly the same direction.
inline Point Aim(const Game& g) {
    const int idx = LockedNode(g);
    return idx >= 0 ? Direction(g.nodes[idx].pos) : Direction(g.aim);
}

template <class Random> void Hit(Game& g, Node& n, Random& random) {
    n.gone = true;
    n.armed = false;
    n.at = g.now;
    --g.leftAlive;
    ++g.combo;
    auto cue = arcade::sfx::impact;
    cue.pitch = 1.f + .075f * (std::min)(g.combo - 1, 7);
    cue.gap = 75;
    g.feedback.Sound(cue);
    arcade::Burst(g.sparks, g.now, n.pos.x, n.pos.y, n.reactor ? 18 : 10, 0, 3.142f, 188.f, true, random);
    if (n.reactor) {
        g.AddPopup({n.pos.x, n.pos.y - 18.f}, "SURGE", 0xFF7A6E);
    } else if (g.combo >= 2) {
        char buf[12]{};
        std::snprintf(buf, sizeof(buf), "x%d", g.combo);
        g.AddPopup({n.pos.x, n.pos.y - 18.f}, buf, 0xFFC961);
    }
    if (!n.reactor) return;
    g.feedback.shake.Kick(g.now, 3.2f, 2.2f, 170);
    g.feedback.Sound(arcade::sfx::blast);
    for (int j = 0; j < g.count; ++j) {
        auto& other = g.nodes[j];
        if (!other.gone && !other.armed && Distance(n.pos, other.pos) <= blastRadius) {
            other.armed = true;
            other.at = g.now;
        }
    }
}

template <class Random> void Step(Game& g, unsigned now, Point aim, bool click, Random&& random) {
    g.feedback.BeginFrame();
    arcade::StepSparks(g.sparks, now, (now - g.now) * .001f, 105);
    g.now = now;
    g.aim = aim;
    if (g.winner) return;
    if (g.cleared) {
        if (now - g.since >= 850) {
            ++g.room;
            Room(g, random);
        }
        return;
    }
    if (click && !g.flying && !g.ChainPending() && g.shots) {
        g.segments = g.MaxSegments();
        g.path = Trace(Aim(g), g.segments);
        g.fired = now;
        g.combo = 0;
        g.travel = 0;
        g.flying = true;
        g.blastActive = false;
        const int chance = g.ExplosiveChance();
        g.explosive = chance > 0 && int(random(100)) < chance;
        --g.shots;
        g.feedback.Sound(g.explosive ? arcade::sfx::boost : arcade::sfx::shot);
        g.feedback.shake.Kick(now, 0, g.explosive ? 2.6f : 1.8f, 110);
        if (g.explosive) {
            g.AddPopup({origin.x, origin.y - 34.f}, "HE PULSE", 0xFFC961);
            arcade::Burst(g.sparks, now, origin.x, origin.y - 12.f, 8, -1.57f, .7f, 140.f, true, random);
        }
    }
    for (int j = 0; j < g.count; ++j) {
        auto& n = g.nodes[j];
        if (n.armed && now - n.at >= 110) Hit(g, n, random);
    }
    if (g.flying) {
        const float pathEnd = g.PathEnd();
        const float end = (std::min)(pathEnd, (now - g.fired) * speed);
        for (int si = 0; si < g.segments; ++si) {
            const auto& s = g.path[si];
            if (s.end <= g.travel || s.start >= end) continue;
            const float a = (std::max)(s.start, g.travel), b = (std::min)(s.end, end);
            for (int j = 0; j < g.count; ++j) {
                auto& n = g.nodes[j];
                if (n.gone) continue;
                const float t = std::clamp(s.start + Dot(n.pos - s.a, s.dir), a, b);
                if (Distance(n.pos, s.At(t)) <= g.Radius()) Hit(g, n, random);
            }
            if (end >= s.end && si + 1 < g.segments) {
                const Point p = s.At(s.end);
                const bool vertical = (p.x <= left + 1.f || p.x >= right - 1.f);
                g.AddBounce(p, vertical);
                g.feedback.Sound(arcade::sfx::wall);
                g.feedback.shake.Kick(now, vertical ? 1.1f : 0.f, vertical ? 0.f : 1.1f, 65);
                arcade::Burst(g.sparks, now, p.x, p.y, g.explosive ? 9 : 6, 0, 3.142f, 138.f, g.explosive, random);
            }
        }
        g.travel = end;
        if (end >= pathEnd) {
            g.flying = false;
            if (g.explosive) {
                const Point p = g.path[g.segments - 1].At(pathEnd);
                g.blastActive = true;
                g.blastPos = p;
                g.blastAt = now;
                g.feedback.shake.Kick(now, 4.0f, 3.0f, 220);
                g.feedback.Sound(arcade::sfx::blast);
                arcade::Burst(g.sparks, now, p.x, p.y, 20, 0, 3.142f, 215.f, true, random);
                g.AddPopup({p.x, p.y - 16.f}, "HE BLAST!", 0xFFC961);
                for (int j = 0; j < g.count; ++j) {
                    auto& n = g.nodes[j];
                    if (!n.gone && Distance(p, n.pos) <= luckBlastRadius) Hit(g, n, random);
                }
            }
        }
    }
    if (!g.leftAlive) {
        g.flying = false;
        g.cleared = true;
        if (g.room == 3) g.winner = 1;
        g.since = now;
        g.feedback.Sound(arcade::sfx::boost);
    } else if (!g.flying && !g.shots && !g.ChainPending()) {
        g.winner = 2;
        g.since = now;
        g.feedback.Sound(arcade::sfx::timeout);
    }
}
} // namespace bankshot
