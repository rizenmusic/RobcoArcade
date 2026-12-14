#pragma once
#include "Arcade.h"
#include "ArcadeLayout.h"
#include "ArcadeFeedback.h"
#include <cstdio>
#include <cstring>

namespace helios {
using arcade::Point;
constexpr float left = 142.5f, top = 48.f, size = 380.f;
// Keep the simulation and all effects in board space. One uniform transform
// preserves the 45-degree joints and is inverted for mouse picking.
inline arcade::Layout BoardLayout(float width, float height, bool full) {
    if (!full) return {width / 665.f, height / 476.f};
    const float scale = arcade::Terminal(width, height).sx * (520.f / size);
    return {scale, scale, width/2 - (left + size/2)*scale, height/2 - (top + size/2)*scale};
}

constexpr int dx[]{0, 1, 0, -1}, dy[]{-1, 0, 1, 0};

constexpr unsigned Rotate(unsigned mask) {
    return ((mask << 1) & 15u) | (mask >> 3);
}

struct Cell {
    unsigned mask = 0; // NESW, two contacts, 15u for overload hazard, or 0 for burnt socket.
    bool fixed = false, cap = false, hazard = false, live = false;
    unsigned depth = 0;
    unsigned litAt = 0;
    int entry = 0;
};

struct Popup {
    Point pos{};
    unsigned at = 0;
    unsigned rgb = 0;
    std::array<char, 16> text{};
    bool on = false;
};

struct Game {
    int level = 0, n = 4, inlet = 0, outlet = 0, selected = 0, required = 0, charged = 0;
    int powered = 0, winner = 0, turned = -1, fixedCount = 0;
    int tipCell = -1, tipDir = -1, shortCell = -1;
    unsigned now = 0, since = 0, startedAt = 0, turnAt = 0, shortAt = 0, limit = 0, grace = 0;
    float heatMs = 0.f;
    bool running = false, warning = false, missingCap = false, shorted = false;
    Point pointer{};
    std::array<Cell, 25> board{};
    std::array<Popup, 4> popups{};
    arcade::Feedback feedback;
    arcade::Sparks<32> sparks;

    float Pitch() const { return size / n; }
    Point Centre(int i) const { return {left + (i % n + .5f) * Pitch(), top + (i / n + .5f) * Pitch()}; }
    int Pick(Point p) const {
        if (p.x < left || p.y < top || p.x >= left + size || p.y >= top + size) return -1;
        return int((p.y - top) / Pitch()) * n + int((p.x - left) / Pitch());
    }
    int Next(int i, int dir) const {
        const int x = i % n + dx[dir], y = i / n + dy[dir];
        return x < 0 || y < 0 || x >= n || y >= n ? -1 : y * n + x;
    }
    unsigned RemainingMs() const {
        if (winner == 1) return 0u;
        if (heatMs >= float(limit)) return 0u;
        return unsigned(float(limit) - heatMs);
    }
    void AddPopup(Point pos, const char* label, unsigned rgb = 0) {
        std::size_t slot = 0;
        for (std::size_t i = 0; i < popups.size(); ++i) {
            if (!popups[i].on || now - popups[i].at >= 780u) {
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
};

// Every normal tile has at most two contacts. Walk the single live trace, never
// retaining charge across a disconnect or wrapping a row at an open end.
inline bool Trace(Game& g) {
    std::array<bool, 25> wasLive{};
    for (int i = 0; i < g.n * g.n; ++i) {
        wasLive[i] = g.board[i].live;
        g.board[i].live = false;
    }
    g.powered = g.charged = 0;
    g.missingCap = false;
    g.shorted = false;
    g.tipCell = -1;
    g.tipDir = -1;
    g.shortCell = -1;
    int i = g.inlet, incoming = 3;
    while (i >= 0) {
        auto& c = g.board[i];
        if (c.live || !(c.mask & (1u << incoming))) break;
        c.live = true;
        c.entry = incoming;
        c.depth = g.powered++;
        if (!wasLive[i]) c.litAt = g.now;
        if (c.hazard) {
            g.shorted = true;
            g.shortCell = i;
            g.tipCell = i;
            g.tipDir = incoming;
            break;
        }
        if (c.cap) ++g.charged;
        int d = 0;
        while (d < 4 && (d == incoming || !(c.mask & (1u << d))))
            ++d;
        if (d == 4) {
            g.tipCell = i;
            g.tipDir = incoming;
            break;
        }
        if (i == g.outlet && d == 1) {
            g.missingCap = g.charged != g.required;
            if (g.missingCap) {
                g.tipCell = i;
                g.tipDir = d;
            }
            return !g.missingCap;
        }
        const int next = g.Next(i, d);
        if (next < 0 || !(g.board[next].mask & (1u << (d ^ 2)))) {
            g.tipCell = i;
            g.tipDir = d;
            break;
        }
        i = next;
        incoming = d ^ 2;
    }
    return false;
}

using Masks = std::array<unsigned, 25>;
struct Route {
    std::array<int, 25> path{};
    Masks solution{};
    int budget = 1500;
    template <class Random> bool Build(const Game& g, int i, int entry, int length, int at, Random& random) {
        if (--budget < 0 || g.n - i % g.n > length - at) return false;
        path[at] = i;
        if (at + 1 == length) {
            solution[i] = (1u << entry) | 2u;
            return true;
        }
        std::array<int, 4> dirs{0, 1, 2, 3};
        for (int j = 3; j > 0; --j)
            std::swap(dirs[j], dirs[random(j + 1)]);
        for (int d : dirs) {
            const int next = g.Next(i, d);
            if (next < 0 || solution[next]) continue;
            solution[i] = (1u << entry) | (1u << d);
            if (Build(g, next, d ^ 2, length, at + 1, random)) return true;
            solution[i] = 0;
        }
        return false;
    }
};

inline constexpr int kCaps[5] = {0, 0, 0, 1, 3};

template <class Random> Game Start(unsigned now, int level, int repair, Random&& random, Masks* witness = nullptr) {
    Game g;
    level = std::clamp(level, 0, 4);
    g.level = level;
    g.n = level < 2 ? 4 : 5;
    g.now = g.since = g.startedAt = now;
    static constexpr unsigned kLimits[5] = {55000u, 48000u, 42000u, 34000u, 27000u};
    static constexpr unsigned kGrace[5] = {0u, 0u, 4000u, 3000u, 2500u};
    static constexpr int kBurnt[5] = {0, 0, 1, 2, 3};
    static constexpr int kHazards[5] = {0, 0, 0, 1, 2};
    g.limit = kLimits[level];
    g.grace = kGrace[level];
    g.required = kCaps[level];
    g.inlet = int(random(g.n)) * g.n;
    int length = 7 + 2 * level;
    Route route;
    if (!route.Build(g, g.inlet, 3, length, 0, random)) {
        // Guaranteed fallback, even with a pathological random source.
        route = {};
        length = 2 * g.n - 1;
        bool down = g.inlet == 0;
        g.inlet = down ? 0 : g.n * (g.n - 1);
        for (int k = 0; k < length; ++k) {
            const int d = (std::min)(k, g.n - 1), x = k - d;
            const int i = route.path[k] = g.inlet + (down ? d : -d) * g.n + x;
            route.solution[i] = k == 0 ? (down ? 12u : 9u) : k < g.n - 1 ? 5u : k == g.n - 1 ? (down ? 3u : 6u) : 10u;
        }
    }
    if (witness) *witness = route.solution;
    g.selected = g.inlet;
    g.pointer = g.Centre(g.inlet);
    g.outlet = route.path[length - 1];
    for (int j = 1; j <= g.required; ++j)
        g.board[route.path[length * j / (g.required + 1)]].cap = true;
    const int targetLocks = repair >= 80 ? 2 : repair >= 50 ? 1 : 0;
    for (int j = 0; j < targetLocks; ++j) {
        const int start = 1 + int(random(length - 2));
        for (int k = 0; k < length - 2; ++k) {
            auto& c = g.board[route.path[1 + (start - 1 + k) % (length - 2)]];
            if (!c.fixed && !c.cap) {
                c.fixed = true;
                ++g.fixedCount;
                break;
            }
        }
    }
    for (int i = 0; i < g.n * g.n; ++i) {
        auto& c = g.board[i];
        c.mask = route.solution[i];
        if (!c.mask) c.mask = random(2) ? 3u : 5u;
        if (c.fixed) continue;
        int turns = int(random(4));
        while (turns--)
            c.mask = Rotate(c.mask);
        if (c.mask == route.solution[i] && (i == g.inlet || random(100) < 65)) c.mask = Rotate(c.mask);
    }
    const int cells = g.n * g.n;
    auto placeOffRoute = [&](int count, bool hazard) {
        for (int j = 0; j < count; ++j) {
            int start = int(random(cells));
            for (int k = 0; k < cells; ++k) {
                int i = (start + k) % cells;
                if (route.solution[i] || !g.board[i].mask || g.board[i].hazard) continue;
                if (hazard) {
                    g.board[i].hazard = true;
                    g.board[i].fixed = true;
                    g.board[i].mask = 15u;
                } else {
                    g.board[i].mask = 0;
                }
                break;
            }
        }
    };
    placeOffRoute(kBurnt[level], false);
    placeOffRoute(kHazards[level], true);
    // Even accidental alternate paths must never start solved.
    auto& inlet = g.board[g.inlet];
    while (inlet.mask & 8u)
        inlet.mask = Rotate(inlet.mask);
    Trace(g);
    g.feedback.Sound(arcade::sfx::mirrorUp);
    return g;
}

template <class Random> void Step(Game& g, unsigned now, Point aim, bool click, Random&& random) {
    g.feedback.BeginFrame();
    const unsigned dtMs = now - g.now;
    arcade::StepSparks(g.sparks, now, dtMs * .001f, 80.f);
    g.now = now;
    if (g.winner) return;
    g.pointer = aim;
    g.selected = g.Pick(aim);

    if (!g.running && g.grace > 0 && now - g.startedAt >= g.grace) {
        g.running = true;
        g.since = now;
    }
    if (g.running) {
        const float rate = g.shorted ? 1.8f : 1.0f;
        g.heatMs += float(dtMs) * rate;
        if (g.heatMs >= float(g.limit)) {
            g.heatMs = float(g.limit);
            g.winner = 2;
            g.since = now;
            g.feedback.Sound(arcade::sfx::powerDown);
            return;
        }
        if (!g.warning && g.RemainingMs() <= 8000u) {
            g.warning = true;
            g.feedback.Sound(arcade::sfx::homing);
        }
    }
    // Ambient spark flicker on an active overload short-circuit.
    if (g.shorted && g.shortCell >= 0 && (now / 180u) != ((now - dtMs) / 180u)) {
        const auto p = g.Centre(g.shortCell);
        arcade::Burst(g.sparks, now, p.x, p.y, 4, 0, 3.14f, 130.f, true, random);
    }

    if (!click || g.selected < 0) return;
    auto& c = g.board[g.selected];
    if (c.fixed || !c.mask) {
        g.feedback.Sound(arcade::sfx::blocked);
        if (c.hazard) g.AddPopup(g.Centre(g.selected), "HAZARD", 0xFF7A6E);
        return;
    }
    if (!g.running) {
        g.running = true;
        g.since = now;
    }
    const int old = g.powered, caps = g.charged;
    const bool wasShort = g.shorted;
    c.mask = Rotate(c.mask);
    g.turned = g.selected;
    g.turnAt = now;
    const bool won = Trace(g);
    if (won) {
        g.winner = 1;
        g.since = now;
        g.feedback.Sound(arcade::sfx::repair);
        g.AddPopup(g.Centre(g.outlet), "ONLINE", 0);
    } else if (g.shorted && !wasShort) {
        g.shortAt = now;
        g.heatMs = (std::min)(float(g.limit), g.heatMs + 3500.f);
        g.feedback.shake.Kick(now, 3.4f, 2.4f, 190);
        g.feedback.Sound(arcade::sfx::blast);
        if (g.shortCell >= 0) {
            const auto p = g.Centre(g.shortCell);
            arcade::Burst(g.sparks, now, p.x, p.y, 14, 0, 3.14f, 165.f, true, random);
            g.AddPopup({p.x, p.y - 16.f}, "SHORT -3.5S", 0xFF7A6E);
        }
        if (g.heatMs >= float(g.limit)) {
            g.winner = 2;
            g.since = now;
            g.feedback.Sound(arcade::sfx::powerDown);
            return;
        }
    } else if (g.charged > caps) {
        g.feedback.Sound(arcade::sfx::boost);
        for (int i = 0; i < g.n * g.n; ++i) {
            if (g.board[i].cap && g.board[i].live && g.board[i].litAt == now) {
                const auto p = g.Centre(i);
                g.AddPopup({p.x, p.y - 18.f}, "+CHG", 0xFFC961);
                break;
            }
        }
    } else if (g.powered > old) {
        auto cue = arcade::sfx::progress;
        cue.gap = 95;
        cue.pitch = 1.f + .025f * g.powered;
        g.feedback.Sound(cue);
    } else {
        g.feedback.Sound(arcade::sfx::wall);
    }
    if (g.powered > old) {
        for (int i = 0; i < g.n * g.n; ++i) {
            if (!g.board[i].live || int(g.board[i].depth) < old) continue;
            const auto p = g.Centre(i);
            arcade::Burst(g.sparks, now, p.x, p.y, 5, 0, 3.14f, 122.f, true, random);
        }
    }
}
} // namespace helios
