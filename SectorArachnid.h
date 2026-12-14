#pragma once
#include "SectorGlitch.h"

namespace sector {

constexpr float kSpiderBlast = 48.f;

// The same moving windows drive the deck markings and the projectile destinations.
inline float WebHalfGap(int level) { return 29.f - level; }

inline float WebGap(const Arachnid& sp, float ageMs)
{
    return sp.gapBase + 36.f * std::sin(ageMs * .0018f);
}

inline void WebVolley(Game& g, unsigned elapsed, bool angry)
{
    auto& sp = g.spider;
    const auto& core = g.enemies[0];
    const float y = core.y + 34, height = kDeck - y;
    const float speed = g.skill.speed * (1.08f + .05f * g.level);
    const float flight = 1000.f * height / speed;
    const float gap = WebGap(sp, elapsed - sp.webStart + flight);
    // Pad for horizontal hit radius, diagonal travel through the deck and drift
    // during the vertical hit interval (including one 8 ms simulation slice).
    const float slope = 14.5f / height;
    const float drift = .0648f * (14500.f / speed + 8.f);
    const auto buffer = [&](float x) {
        return (WebHalfGap(g.level) + 15.5f + slope * std::fabs(x - core.x) + drift + 1.f) / (1.f - slope);
    };
    const float left = buffer(gap), right = buffer(kWidth - gap);
    std::array<float, 12> points{0, gap - left, gap + left, kWidth - gap - right, kWidth - gap + right, kWidth};
    int n = 6;
    const int shots = 9 + int(angry);
    // Subdivide only occupied lanes. Alternate the bias without moving the holes.
    while (n - 2 < shots) {
        int widest = 0;
        float width = 0;
        for (int i = 0; i + 1 < n; ++i) {
            const float mid = (points[i] + points[i + 1]) * .5f;
            if (std::fabs(mid - gap) < left || std::fabs(mid - (kWidth - gap)) < right) continue;
            if (points[i + 1] - points[i] > width) {
                widest = i;
                width = points[i + 1] - points[i];
            }
        }
        for (int i = n; i > widest + 1; --i) points[i] = points[i - 1];
        points[widest + 1] = points[widest] + width * (sp.barrageStep % 2 ? .57f : .43f);
        ++n;
    }
    for (int i = 1; i < n - 1; ++i) Launch(g, core.x, y, points[i], speed);
    sp.clearAt = (std::max)(sp.clearAt, elapsed + static_cast<unsigned>(flight + 14500.f / speed) + 10);
    ++sp.barrageStep;
    sp.nextBarrage = elapsed + 336 - 6 * g.level;
    g.feedback.Sound(sfx::volley);
}

template<class Random>
void StartArachnidSpecial(Game& g, unsigned elapsed, Random& random)
{
    auto& sp = g.spider;
    const auto& core = g.enemies[0];
    const bool angry = g.hull * 2 <= g.maxHull;
    const int phase = sp.cycle++ % 3;
    const unsigned period = 3220 - 50 * g.level - (angry ? 320 : 0);
    g.specialAt = elapsed;
    g.nextSpecial = elapsed + period;

    if (phase == 0) {
        // Web AoE + dense barrage!
        g.feedback.Sound(sfx::charge);
        const float halfW = 114.f + 4.f * g.level;
        const unsigned dur = 4200 + 260 * g.level;
        const float first = std::clamp(g.ship, halfW + 16.f, kWidth - halfW - 16.f);
        const float second = first > kWidth / 2
            ? std::clamp(first - 2.3f * halfW, halfW + 16.f, kWidth - halfW - 16.f)
            : std::clamp(first + 2.3f * halfW, halfW + 16.f, kWidth - halfW - 16.f);
        sp.webs[0] = {true, first, halfW, elapsed + dur};
        sp.webs[1] = {true, second, halfW, elapsed + dur};
        sp.webStart = sp.guideAt = elapsed;
        // In later cycles wait for any previously fired aimed shots to pass.
        for (const auto& s : g.hostile) {
            if (!s.on || s.dy <= 0 || s.y >= kDeck + 14.5f) continue;
            const float remaining = (kDeck + 14.5f - s.y) * 1000.f / s.dy;
            sp.guideAt = (std::max)(sp.guideAt, elapsed + static_cast<unsigned>(remaining) + 1);
        }
        sp.gapBase = std::clamp((std::min)(g.ship, kWidth - g.ship), 170.f, 306.f);
        sp.barrageUntil = elapsed + 2750 + 30 * g.level;
        sp.clearAt = sp.barrageUntil;
        g.attacker = -1; // Cancel any pending aimed burst before advertising the gaps.
        sp.nextBarrage = elapsed + 480;
        sp.barrageStep = 0;
    } else if (phase == 1) {
        // Digital Cocoons -> Kamikaze Spiderlings if not destroyed in time!
        g.feedback.Sound(sfx::launch);
        constexpr int count = 4, hp = 3;
        const unsigned hatch = 2460 - 60 * g.level - (angry ? 220 : 0);
        int spawned = 0;
        for (int i = 0; i < count; ++i) {
            if (sp.cocoons[i].alive) continue;
            const float frac = static_cast<float>(spawned) / (count - 1);
            const float cx = 130.f + frac * (kWidth - 260.f) + static_cast<float>(static_cast<int>(random(81)) - 40);
            const float ty = 295.f + 38.f * (spawned % 2);
            sp.cocoons[i] = {true, hp, hp, std::clamp(cx, 70.f, kWidth - 70.f), core.y + 30.f, ty, elapsed + hatch + 180u * spawned};
            ++spawned;
        }
    } else {
        // Telegraph the full sequence, with longer warnings on easier locks.
        g.feedback.Sound(sfx::target);
        constexpr int count = 5;
        const unsigned warn = 560 - 20 * g.level - (angry ? 35 : 0);
        const unsigned stagger = 276 - 12 * g.level;
        sp.slams = {};
        for (int i = 0; i < count; ++i) {
            float sx = 0;
            if (i == 0) {
                sx = std::clamp(g.ship, 58.f, kWidth - 58.f);
            } else {
                const float laneW = (kWidth - 140.f) / static_cast<float>(count);
                const float base = 70.f + laneW * (static_cast<float>((i + static_cast<int>(random(count))) % count) + 0.5f);
                sx = std::clamp(base + static_cast<float>(static_cast<int>(random(71)) - 35), 58.f, kWidth - 58.f);
            }
            const unsigned wAt = elapsed + i * stagger;
            sp.slams[i] = {true, sx, wAt, wAt + warn, wAt + warn + 200, false, i % 6};
        }
    }
}

template<class Random>
bool UpdateArachnid(Game& g, unsigned elapsed, unsigned previous, float dt, Random& random)
{
    auto& sp = g.spider;
    auto& fx = g.feedback;
    const bool angry = g.hull * 2 <= g.maxHull;
    bool hit = false;

    if (elapsed >= g.nextSpecial) StartArachnidSpecial(g, elapsed, random);

    // Expire webs
    for (auto& w : sp.webs) {
        if (w.on && elapsed >= w.endAt) w.on = false;
    }

    // Web barrage fire
    if (sp.barrageUntil && elapsed < sp.barrageUntil && elapsed >= sp.nextBarrage) {
        WebVolley(g, elapsed, angry);
    }

    // Cocoons descend and hatch into spiderlings
    for (auto& c : sp.cocoons) {
        if (!c.alive) continue;
        c.y = (std::min)(c.targetY, c.y + 240.f * dt);
        if (elapsed >= c.hatchAt) {
            c.alive = false;
            fx.Sound(sfx::tick);
            arcade::Burst(g.sparks, g.now, c.x, c.y, 5, 1.57f, 1.4f, 120, false, random);
            for (auto& s : sp.spiderlings) {
                if (s.alive) continue;
                s = {true, c.x, c.y, 0, 0, false};
                break;
            }
        }
    }

    // Spiderlings drop, dash toward player, and explode
    for (auto& s : sp.spiderlings) {
        if (!s.alive) continue;
        if (!s.landed) {
            s.y += (310.f + 22.f * g.level) * dt;
            if (s.y >= kDeck - 22.f) {
                s.y = kDeck - 22.f;
                s.landed = true;
                s.burstAt = elapsed + 480 - 30 * g.level;
                const float dir = g.ship >= s.x ? 1.f : -1.f;
                s.dx = dir * (165.f + 22.f * g.level);
            }
        } else if (elapsed < s.burstAt) {
            s.x = std::clamp(s.x + s.dx * dt, kMargin, kWidth - kMargin);
        } else {
            if (previous < s.burstAt) {
                fx.Sound(sfx::blast);
                fx.shake.Kick(g.now, 0, 3.f, 130);
                arcade::Burst(g.sparks, g.now, s.x, kDeck, 8, -1.57f, 1.6f, 180, true, random, "*/\\01");
            }
            if (elapsed < s.burstAt + 150) {
                if (g.Crosses(s.x, kSpiderBlast)) hit = true;
            } else {
                s.alive = false;
            }
        }
    }

    // Articulated leg slams
    const float slamRadius = 36.f + 3.f * g.level;
    for (auto& sl : sp.slams) {
        if (!sl.on) continue;
        if (elapsed >= sl.endAt) {
            sl.on = false;
            continue;
        }
        if (elapsed >= sl.hitAt) {
            if (!sl.struck) {
                sl.struck = true;
                fx.Sound(sfx::slam);
                fx.shake.Kick(g.now, 0, 4.5f, 160);
                arcade::Burst(g.sparks, g.now, sl.x, kDeck + 8, 7, -1.57f, 1.4f, 200, false, random, "/\\|*01");
            }
            if (g.Crosses(sl.x, slamRadius)) hit = true;
        }
    }
    return hit;
}

template<class Random>
bool HitArachnidAdds(Game& g, Shot& s, Events& events, Random& random)
{
    auto& sp = g.spider;
    auto& fx = g.feedback;
    for (auto& c : sp.cocoons) {
        if (!c.alive || std::fabs(s.x - c.x) > 22.f || std::fabs(s.y - c.y) > 22.f) continue;
        s.on = false;
        if (--c.hp <= 0) {
            c.alive = false;
            events.destroyed = true;
            fx.Sound(sfx::destroyed);
            fx.shake.Kick(g.now, 1.5f, 1.5f, 100);
            arcade::Burst(g.sparks, g.now, c.x, c.y, 6, 0, 3.14f, 130, true, random);
            if (!g.drop.on && random(3) == 0) g.drop = {true, g.shields < kShields, c.x, c.y};
        } else {
            fx.Sound(sfx::impact);
            arcade::Burst(g.sparks, g.now, s.x, s.y, 3, 1.57f, 1.2f, 90, false, random);
        }
        return true;
    }
    for (auto& sl : sp.spiderlings) {
        if (!sl.alive || (sl.burstAt && g.now - g.start >= sl.burstAt)) continue;
        if (std::fabs(s.x - sl.x) > 18.f || std::fabs(s.y - sl.y) > 18.f) continue;
        s.on = false;
        sl.alive = false;
        events.destroyed = true;
        fx.Sound(sfx::destroyed);
        arcade::Burst(g.sparks, g.now, sl.x, sl.y, 5, 0, 3.14f, 120, true, random);
        return true;
    }
    return false;
}

} // namespace sector
