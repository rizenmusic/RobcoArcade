#pragma once
#include "SectorState.h"

namespace sector {

inline float Lead(const Game& g)
{
    return std::clamp(g.ship + std::clamp(g.velocity * 0.36f, -155.f, 155.f), kMargin, kWidth - kMargin);
}

inline void DamageCore(Game& g, unsigned now)
{
    g.flashUntil = now + 65;
    if (--g.hull == 0) {
        g.enemies[0].alive = false;
        g.winner = 1;
    }
}

// Rest times in ms, measured after the last pellet clears the deck.
// The last 570 ms before OVERLOAD always telegraph the fold.
struct GlitchTiming {
    unsigned afterPulse, beforeFold, wingStun, coreStun, beforeClones, afterClones;
};
constexpr GlitchTiming kGlitchTiming[] = {
    {250, 1000, 360, 1050, 600, 1000},
    {240,  940, 340, 1000, 540,  900},
    {230,  880, 320,  950, 440,  700},
    {220,  820, 300,  700, 300,  500},
    {210,  760, 280,  600, 200,  300}
};
constexpr unsigned kGuardBreak = 160;

inline void GlitchLink(Game& g, unsigned traceAt)
{
    auto& z = g.glitch;
    const auto& timing = kGlitchTiming[g.level];
    // Both combinations fire from y=187. Budget two substeps for rounding.
    const unsigned travel = static_cast<unsigned>((kDeck + 15 - 187) * 1000 / g.skill.speed) + 16;
    z.attacks = 0;
    z.restAt = 0;
    z.sniper = {traceAt};
    g.nextAttack = traceAt + 456;
    z.bomb = {g.nextAttack + travel + timing.afterPulse};
    z.mergeAt = z.bomb.start + 420 + travel + timing.beforeFold;
}

// The last projectile can be a slow DESYNC pellet. Include the full contact
// band and one substep for a split before counting a recovery interval.
inline unsigned GlitchClearAt(const Game& g, unsigned now)
{
    unsigned clear = now;
    for (const auto& s : g.hostile) {
        if (!s.on || s.dy <= 0 || s.y >= kDeck + 15) continue;
        clear = (std::max)(clear, now + 8 + static_cast<unsigned>((kDeck + 15 - s.y) * 1000 / s.dy));
    }
    return clear;
}

inline void InterruptGlitch(Game& g, unsigned now, bool shield)
{
    auto& z = g.glitch;
    const auto& timing = kGlitchTiming[g.level];
    const unsigned pausedUntil = (std::max)({now, z.breakUntil, z.stunnedUntil});
    if (shield) {
        z.breakUntil = now + kGuardBreak;
    } else {
        z.anchor = g.enemies[0].x;
        z.stunAt = now;
        z.stunnedUntil = now + (z.linked() ? timing.wingStun : timing.coreStun);
        g.feedback.Sound(sfx::error);
        g.flashUntil = now + 125;
    }
    if (!z.linked()) {
        // Only destroying both wings clears the arena and resets the pattern.
        g.attacker = -1;
        g.hostile = {};
        z.sniper = {};
        z.bomb = {};
        z.attacks = z.restAt = 0;
        g.nextAttack = z.stunnedUntil + 360;
        return;
    }

    // Pause pending attacks in place. A live beam, bomb or pellet finishes normally.
    const unsigned pause = (std::max)({pausedUntil, z.breakUntil, z.stunnedUntil}) - pausedUntil;
    if (z.merged()) {
        z.mergedAt += pause;
        return;
    }
    g.nextAttack += pause;
    z.mergeAt += pause;
    if (!z.hp[0]) z.sniper = {};
    if (z.sniper.start && !z.sniper.fired) {
        z.sniper.start += pause;
        if (z.sniper.fire) z.sniper.fire += pause;
    }
    if (!z.hp[1] && z.bomb.impact) z.bomb = {};
    if (z.bomb.start && !z.bomb.impact) z.bomb.start += pause;
}

inline void HitGlitch(Game& g, int node, unsigned now, Events& events)
{
    auto& z = g.glitch;
    if (!node) {
        // Linked copies absorb two of every three hits. Overload exposes the whole hull.
        if (z.linked() && !z.merged() && ++z.armour < 3) return;
        z.armour = 0;
        DamageCore(g, now);
        return;
    }
    if (--z.hp[node - 1]) return;
    g.enemies[node].alive = false;
    events.destroyed = true;
    g.feedback.Sound(sfx::destroyed);
    g.feedback.shake.Kick(g.now, node == 1 ? 5.f : -5.f, 3, 210);
    if (node == 2) z.guard = 0;
    InterruptGlitch(g, now, false);
    if (!z.linked()) g.feedback.shake.Kick(g.now, -6, 5, 260);
}

inline void MoveGuard(Game& g, float dt)
{
    auto& z = g.glitch;
    if (!z.guard) return;
    const float step = (320 + 45 * g.level) * dt;
    const float goal = std::clamp(g.ship, kGuardHalf, kWidth - kGuardHalf);
    z.guardX += std::clamp(goal - z.guardX, -step, step);
}

template<class Random>
bool BlockShot(Game& g, Shot& shot, unsigned now, Events& events, Random& random)
{
    auto& z = g.glitch;
    if (!z.guard || std::fabs(shot.x - z.guardX) > kGuardHalf ||
        std::fabs(shot.y - kGuardY) > 8) return false;
    shot.on = false;
    z.blockUntil = now + 90;
    if (!--z.guard) {
        g.feedback.Sound(sfx::blast);
        g.feedback.shake.Kick(g.now, 0, 4, 150);
        InterruptGlitch(g, now, true);
        events.destroyed = true;
    } else g.feedback.Sound(sfx::blocked);
    arcade::Burst(g.sparks, g.now, shot.x, kGuardY, z.guard ? 2 : 10, 1.57f, 1.6f, 128, false, random);
    return true;
}

// Each wing spends its slot once. A destroyed wing leaves its slot empty.
template<class Random>
bool GlitchWings(Game& g, unsigned now, Random& random)
{
    auto& z = g.glitch;
    if (!z.linked() || z.merged()) return false;
    bool hit = false;
    auto& s = z.sniper;
    constexpr unsigned track = 490, flash = 180;
    const unsigned delay = 400 - 30 * g.level;
    if (z.hp[0] && s.start && now >= s.start && (!z.interrupted(now) || s.fired)) {
        if (now < s.start + track) {
            if (!s.tracking) g.feedback.Sound(sfx::homing);
            s.tracking = true;
            s.aim = g.ship;
            s.radius = 42.f + 5 * g.level;
        } else {
            s.tracking = false;
            s.fire = s.start + track + delay;
            if (now >= s.fire + flash) {
                s = {};
            } else if (now >= s.fire) {
                if (!s.fired) {
                    g.feedback.Sound(sfx::beam);
                    arcade::Burst(g.sparks, g.now, s.aim, kDeck + 12, 12, -1.57f, 1.22f, 265, false, random, "01");
                }
                s.fired = true;
                hit = g.Crosses(s.aim, s.radius);
            }
        }
    }
    auto& b = z.bomb;
    const unsigned flight = 840 - 60 * g.level;
    if (b.start && now >= b.start && (!z.interrupted(now) || b.impact)) {
        // A guarded operator spends this slot defending. Never launch a late bomb in IDLE.
        if (!z.hp[1] || z.guard) { b = {}; return hit; }
        if (!b.impact) {
            g.feedback.Sound(sfx::tick);
            const auto& d = g.enemies[2];
            b = {now, now + flight, d.x, d.y + 33, Lead(g), 56.f + 5 * g.level};
        }
        if (now >= b.impact + kBombBlast) b = {};
        else if (now >= b.impact) {
            if (!b.burst) {
                b.burst = true;
                g.feedback.Sound(sfx::blast);
                g.feedback.shake.Kick(g.now, 0, 3, 135);
                arcade::Burst(g.sparks, g.now, b.target, kDeck + 12, 10, -1.57f, 1.35f, 250, false, random, "01*+");
            }
            hit |= g.Crosses(b.target, b.radius);
        }
    }
    return hit;
}

// The core telegraphs the volley on its face. Only the sniper draws a sight.
template<class Aim>
void GlitchTargets(const Game& g, Aim&& aim)
{
    const auto& z = g.glitch;
    if (z.mode == BurstMode::Fracture) {
        aim(g.lock);
        return;
    }
    if (z.mode == BurstMode::Fan || z.mode == BurstMode::Pulse) {
        // The fan fills the pulse gaps. Leave both edges open on Very Easy and Easy.
        constexpr int lanes = 12;
        constexpr float pitch = kWidth / lanes;
        const int inset = g.level < 2 ? 1 : 0;
        const bool fan = z.mode == BurstMode::Fan;
        for (int i = inset; i < lanes + int(fan) - inset; ++i) aim((i + (fan ? 0.f : .5f)) * pitch);
        return;
    }
    for (int j = -g.spread; j <= g.spread; ++j) aim(g.lock + j * 116.f);
}

template<class Random>
void GlitchClones(Game& g, unsigned now, Random& random)
{
    auto& z = g.glitch;
    if (z.linked() || z.stunned(now) || !z.cloneAt) return;
    if (!z.cloneUntil && now >= z.cloneAt) {
        z.cloneUntil = now + 1350 - 70 * g.level;
        z.cloneFired = false;
        z.cloneOffset = 220.f + 16.f * g.level;
        z.restAt = 0;
        g.feedback.Sound(sfx::glitch);
        g.feedback.shake.Kick(g.now, 3, -2, 110);
    }
    if (!z.cloneUntil) return;
    const unsigned fireAt = z.cloneUntil - 560;
    if (!z.cloneFired && now >= fireAt) {
        z.cloneFired = true;
        const auto& core = g.enemies[0];
        const float speed = g.skill.speed * (1.16f + 0.04f * g.level);
        const int halfFan = g.level >= 3 ? 1 : 0;
        for (int k = -1; k <= 1; ++k) {
            const float cx = std::clamp(core.x + k * z.cloneOffset, 64.f, kWidth - 64.f);
            // Clones fire crossing shots framing and converging on the player's position.
            const float target = g.ship + k * (k == 0 ? 0.f : 72.f - 6.f * g.level);
            for (int j = -halfFan; j <= halfFan; ++j) {
                Launch(g, cx, core.y + 35, target + j * 96.f, speed);
            }
        }
        z.restAt = GlitchClearAt(g, now);
        g.nextAttack = z.restAt + kGlitchTiming[g.level].afterClones + 360;
        g.feedback.Sound(sfx::volley);
        g.feedback.shake.Kick(g.now, 0, 3, 120);
    }
    if (now >= z.cloneUntil) {
        const auto& core = g.enemies[0];
        for (float sign : {-1.f, 1.f}) {
            const float cx = std::clamp(core.x + sign * z.cloneOffset, 64.f, kWidth - 64.f);
            arcade::Burst(g.sparks, g.now, cx, core.y, 6, 0, 3.14f, 140, false, random, "01");
        }
        z.cloneUntil = 0;
        z.cloneAt = 0;
    }
}

inline void GlitchAttack(Game& g, unsigned now)
{
    auto& z = g.glitch;
    const bool rage = !z.linked();
    if (z.interrupted(now) || z.merged() || z.cloneAt) return;
    if (!rage && z.attacks == 2 && g.attacker < 0) return;
    if (g.attacker < 0 && now + (rage ? 360 : 420) >= g.nextAttack) {
        g.attacker = 0;
        const unsigned modes = rage ? (g.level < 2 ? 3u : 4u) : 2u;
        z.mode = static_cast<BurstMode>(z.attacks++ % modes);
        z.restAt = 0;
        g.spread = 1 + (std::max)(0, g.level - 2) + int(rage);
        g.warningAt = now;
        g.feedback.Sound(sfx::target);
        g.lock = g.ship;
    }
    if (g.attacker < 0 || now < g.nextAttack) return;
    const auto& source = g.enemies[0];
    const float speed = g.skill.speed * (rage ? (g.level >= 3 ? 1.5f : 1.25f) : 1.f);
    GlitchTargets(g, [&](float x) {
        const float scale = z.mode != BurstMode::Desync ? 1.f : x == g.lock ? 1.45f : 0.83f;
        Launch(g, source.x, source.y + 35, x, speed * scale, z.mode == BurstMode::Fracture);
    });
    g.attacker = -1;
    if (!rage) {
        z.restAt = GlitchClearAt(g, now);
        if (z.attacks == 1) g.nextAttack = z.bomb.start + 420;
    } else if (z.attacks % 2) {
        g.nextAttack = now + g.skill.interval * 65 / 100;
    } else {
        z.restAt = GlitchClearAt(g, now);
        z.cloneAt = z.restAt + kGlitchTiming[g.level].beforeClones;
    }
}

inline void Overload(Game& g, unsigned now)
{
    auto& z = g.glitch;
    if (!z.linked() || z.interrupted(now)) return;
    if (!z.merged() && now >= z.mergeAt) {
        g.attacker = -1;
        z.mergedAt = now;
        z.restAt = 0;
        z.sniper = {};
        z.bomb = {};
        z.volley = 0;
        g.hostile = {};
    }
    if (!z.merged()) return;
    const unsigned age = now - z.mergedAt;
    if (age >= 2680) {
        z.mergedAt = 0;
        GlitchLink(g, (std::max)(now + 600, GlitchClearAt(g, now)));
        return;
    }

    // A live shield keeps its operator busy even during overload.
    // On hard locks the last row should reach the deck before the wings separate.
    const bool hard = g.level >= 3;
    const unsigned fireAt = hard ? 500 + 560 * z.volley : 600 + 700 * z.volley;
    if (z.volley < 3 && age >= fireAt) {
        // On Hard and Very Hard each head covers a 285-unit strip with four shots.
        const int count = hard ? 4 : (g.level <= 1 ? 2 : 3);
        const float pitch = hard ? 285.f / count : 94.f;
        const bool middle = z.volley == 1;
        const float shift = hard ? (middle ? pitch / 2 : 0.f) : (middle ? 44.f : -16.f);
        for (int i = 0; i < 3; ++i) {
            const auto& d = g.enemies[i];
            if (!d.alive || (i == 2 && z.guard)) continue;
            const float x = kWidth / 2 + (i == 0 ? 0 : i == 1 ? -285.f : 285.f);
            for (int j = 0; j < count; ++j)
                Launch(g, d.x, d.y + 35, x + (j - (count - 1) * 0.5f) * pitch + shift,
                       g.skill.speed * (hard ? 1.35f : 1.f));
        }
        ++z.volley;
        g.feedback.Sound(sfx::volley);
        g.feedback.shake.Kick(g.now, 0, 2.5f, 120);
        DamageCore(g, now);
    }
}

} // namespace sector
