#pragma once
#include "SectorArachnid.h"

namespace sector {

// A bank shot from the cannon on that side: the barrel swings toward the plate it will strike.
inline bool AddSentryRicochet(SentryState& st, float x, float y, float side, float wallX,
                              float targetX, unsigned fireAt, float speed)
{
    const float mirror = 2.f * wallX - targetX;
    const auto plate = [&](float fromX, float fromY) {
        return std::clamp(fromY + (kDeck - fromY) * (wallX - fromX) / (mirror - fromX), kHudY + 30.f, kDeck - 40.f);
    };
    const float shoulderX = x + side * kSentryShoulderX, shoulderY = y + kSentryShoulderY;
    if (std::fabs(mirror - shoulderX) < 1.f) return false;
    const auto m = SentryMuzzle(x, y, side, wallX, plate(shoulderX, shoulderY));
    const float fromX = m.x, fromY = m.y;
    for (auto& gd : st.guides) {
        if (gd.on) continue;
        const float denom = mirror - fromX;
        if (std::fabs(denom) < 1.f) return false;
        const float wallY = plate(fromX, fromY);
        gd = {true, fromX, fromY, wallX, wallY, targetX, fireAt, fireAt + 300, false, speed};
        return true;
    }
    return false;
}

template<class Random>
bool UpdateSentry(Game& g, unsigned elapsed, float dt, Random& random)
{
    auto& st = g.sentry;
    auto& fx = g.feedback;
    const auto& core = g.enemies[0];
    const bool angry = g.hull * 2 <= g.maxHull;
    bool hit = false;

    if (st.stunned(elapsed)) return false;

    // Launch next special attack when idle and ready.
    if (!st.active && elapsed >= g.nextSpecial) {
        st.active = true;
        st.moveAt = elapsed;
        st.burstLeft = 0;
        st.guides = {};
        const int phase = st.cycle++ % 4;
        if (phase == 0) {
            st.move = SentryMove::PrismCross;
            st.braced = false;
            st.crossLeft = (g.level >= 3 || angry) ? 3 : 2;
            st.nextCross = elapsed;
        } else if (phase == 1) {
            st.move = SentryMove::Ricochet;
            st.braced = true;
            st.braceAt = elapsed;
            st.anchorX = std::clamp(core.x, 220.f, kWidth - 220.f);
            st.ricochetLeft = (g.level >= 3 || angry) ? 3 : 2;
            st.nextRicochet = elapsed + 220;
            fx.Sound(sfx::charge);
        } else if (phase == 2) {
            st.move = SentryMove::Mortar;
            st.braced = false;
            st.shells = {};
            const int count = (std::min)(4, 2 + (g.level >= 1 ? 1 : 0) + ((g.level >= 3 || angry) ? 1 : 0));
            const int hp = g.level >= 3 ? 3 : 2;
            const float vy = 165.f + 16.f * g.level;
            // Spread mortar drop lanes with guaranteed safe gaps, including one near the player.
            const float span = kWidth - 200.f;
            const float step = span / static_cast<float>(count);
            for (int i = 0; i < count; ++i) {
                float tx = 100.f + (i + 0.5f) * step;
                if (i == 0) tx = std::clamp(g.ship, 100.f, kWidth - 100.f);
                else {
                    // Keep at least 125 px separation from slot 0 so a safe pocket always exists.
                    if (std::fabs(tx - st.shells[0].x) < 125.f) {
                        tx = st.shells[0].x + (tx >= st.shells[0].x ? 135.f : -135.f);
                        tx = std::clamp(tx, 96.f, kWidth - 96.f);
                    }
                }
                st.shells[i] = {true, hp, hp, tx, kHudY + 26.f, vy, elapsed + 140u * static_cast<unsigned>(i), 0, 0, false};
            }
            fx.Sound(sfx::launch);
        } else {
            st.move = SentryMove::Shield;
            st.braced = true;
            st.braceAt = elapsed;
            st.anchorX = std::clamp(core.x, 230.f, kWidth - 230.f);
            st.shieldMax = 5 + g.level / 2;
            st.shieldHp = st.shieldMax;
            const unsigned chargeMs = 1750u - 70u * static_cast<unsigned>(g.level);
            st.beamStart = elapsed;
            st.beamFireAt = elapsed + chargeMs;
            st.beamEndAt = st.beamFireAt + 240u;
            st.beamFired = false;
            st.beamRadius = 115.f + 8.f * g.level;
            // Light pressure ricochets during shield charge so player must dodge while breaking shield.
            st.ricochetLeft = g.level >= 2 ? 2 : 1;
            st.nextRicochet = elapsed + 360u;
            fx.Sound(sfx::charge);
        }
    }

    // Update active ricochet guides (used by Ricochet Volley and Shield light pressure).
    for (auto& gd : st.guides) {
        if (!gd.on) continue;
        if (!gd.fired && elapsed >= gd.fireAt) {
            gd.fired = true;
            const float mirror = 2.f * gd.wallX - gd.targetX;
            Launch(g, gd.fromX, gd.fromY, mirror, gd.speed, false, true);
            fx.Sound(sfx::volley);
        }
        if (elapsed >= gd.endAt) gd.on = false;
    }

    if (st.active) {
        const unsigned cooldown = 2150u - 90u * static_cast<unsigned>(g.level) - (angry ? 160u : 0u);
        if (st.move == SentryMove::PrismCross) {
            if (st.crossLeft > 0 && elapsed >= st.nextCross) {
                --st.crossLeft;
                fx.Sound(sfx::charge);
                const unsigned warn = (std::max)(380u, 620u - 45u * static_cast<unsigned>(g.level) - (angry ? 30u : 0u));
                const float rad = 22.f + 2.5f * g.level;
                const float spread = 104.f - 8.f * g.level;
                const float aimC = std::clamp(g.ship, 150.f, kWidth - 150.f);
                const auto l = SentryMuzzle(core.x, core.y, -1.f, 70.f, 305.f);
                const auto r = SentryMuzzle(core.x, core.y, 1.f, kWidth - 70.f, 305.f);
                AddBeam(g, l.x, l.y, aimC + spread, rad, elapsed, warn, 190, 70.f, 305.f, 0);
                AddBeam(g, r.x, r.y, aimC - spread, rad, elapsed, warn, 190, kWidth - 70.f, 305.f, 0);
                st.nextCross = elapsed + warn + 240u;
            }
            const bool anyBeam = std::any_of(g.beams.begin(), g.beams.end(), [](const BeamStrike& b) { return b.on; });
            if (st.crossLeft == 0 && !anyBeam) {
                st.active = false;
                st.nextBurst = elapsed + 420u;
                g.nextSpecial = elapsed + cooldown;
            }
        } else if (st.move == SentryMove::Ricochet) {
            if (st.ricochetLeft > 0 && elapsed >= st.nextRicochet) {
                const int idx = st.ricochetLeft;
                --st.ricochetLeft;
                const unsigned warnMs = (std::max)(400u, 580u - 35u * static_cast<unsigned>(g.level));
                const float spd = g.skill.speed * (0.94f + 0.03f * g.level);
                const float shift = (idx % 2 == 0) ? 72.f : -44.f;
                const float leftTarget = std::clamp(g.ship - 68.f + shift, 92.f, kWidth - 140.f);
                const float rightTarget = std::clamp(g.ship + 68.f - shift, 140.f, kWidth - 92.f);
                AddSentryRicochet(st, core.x, core.y, -1.f, kBounceWall, leftTarget, elapsed + warnMs, spd);
                AddSentryRicochet(st, core.x, core.y, 1.f, kWidth - kBounceWall, rightTarget, elapsed + warnMs + 140u, spd);
                fx.Sound(sfx::target);
                st.nextRicochet = elapsed + 640u - 30u * static_cast<unsigned>(g.level);
            }
            const bool anyGuide = std::any_of(st.guides.begin(), st.guides.end(), [](const RicochetGuide& gd) { return gd.on; });
            if (st.ricochetLeft == 0 && !anyGuide) {
                st.active = false;
                st.braced = false;
                st.nextBurst = elapsed + 480u;
                g.nextSpecial = elapsed + cooldown;
            }
        } else if (st.move == SentryMove::Mortar) {
            bool anyAlive = false;
            for (auto& sh : st.shells) {
                if (!sh.alive) continue;
                anyAlive = true;
                if (!sh.exploded) {
                    if (elapsed >= sh.warnAt) sh.y += sh.vy * dt;
                    if (sh.y >= kDeck - 10.f) {
                        sh.y = kDeck - 10.f;
                        sh.exploded = true;
                        sh.burstAt = elapsed + 170u;
                        fx.Sound(sfx::blast);
                        fx.shake.Kick(g.now, 0, 3.5f, 140);
                        arcade::Burst(g.sparks, g.now, sh.x, kDeck + 8, 9, -1.57f, 1.5f, 210, false, random, "01*");
                    }
                } else {
                    if (g.Crosses(sh.x, kMortarRadius)) hit = true;
                    if (elapsed >= sh.burstAt) sh.alive = false;
                }
            }
            if (!anyAlive) {
                st.active = false;
                st.nextBurst = elapsed + 420u;
                g.nextSpecial = elapsed + cooldown;
            }
        } else {
            // Stagger Shield: charge central beam while applying light ricochet pressure.
            if (!st.beamFired && st.ricochetLeft > 0 && elapsed >= st.nextRicochet) {
                const bool leftWall = (st.ricochetLeft % 2) == 1;
                --st.ricochetLeft;
                const float wallX = leftWall ? kBounceWall : kWidth - kBounceWall;
                const float targetX = std::clamp(g.ship, 108.f, kWidth - 108.f);
                const float spd = g.skill.speed * 0.80f;
                AddSentryRicochet(st, core.x, core.y, leftWall ? -1.f : 1.f, wallX, targetX, elapsed + 540u, spd);
                fx.Sound(sfx::target);
                st.nextRicochet = elapsed + 580u;
            }
            if (!st.beamFired && elapsed >= st.beamFireAt) {
                st.beamFired = true;
                fx.Sound(sfx::beam);
                fx.shake.Kick(g.now, 0, 5.5f, 190);
                arcade::Burst(g.sparks, g.now, core.x, kDeck + 10, 12, -1.57f, 1.5f, 240, false, random, "01*");
            }
            if (st.beamFired && elapsed < st.beamEndAt) {
                if (g.Crosses(core.x, st.shieldBeamRadius())) hit = true;
            }
            if (elapsed >= st.beamEndAt) {
                st.shieldHp = 0;
                st.active = false;
                st.braced = false;
                st.nextBurst = elapsed + 520u;
                g.nextSpecial = elapsed + cooldown;
            }
        }
        return hit;
    }

    // Between specials: tracking turret barrel turns smoothly toward ship and fires 3-shot aimed bursts.
    const float trackSpeed = 230.f + 35.f * g.level;
    st.turretAim += std::clamp(g.ship - st.turretAim, -trackSpeed * dt, trackSpeed * dt);
    st.turretAim = std::clamp(st.turretAim, kMargin, kWidth - kMargin);
    if (st.burstLeft == 0 && elapsed >= st.nextBurst) {
        st.burstLeft = 3;
        st.nextShot = elapsed + 380u;
        fx.Sound(sfx::target);
    } else if (st.burstLeft > 0 && elapsed >= st.nextShot) {
        Launch(g, core.x, core.y + 38.f, st.turretAim, g.skill.speed * 1.05f);
        st.lastShot = elapsed;
        --st.burstLeft;
        fx.Sound(sfx::volley);
        if (st.burstLeft > 0) st.nextShot = elapsed + 160u;
        else st.nextBurst = elapsed + 960u - 55u * static_cast<unsigned>(g.level);
    }
    return hit;
}

template<class Random>
bool HitSentryAdds(Game& g, Shot& s, unsigned elapsed, Events& events, Random& random)
{
    auto& st = g.sentry;
    auto& fx = g.feedback;
    const auto& core = g.enemies[0];
    // 1. Interceptable Mortar shells
    for (auto& sh : st.shells) {
        if (!sh.alive || sh.exploded) continue;
        if (std::fabs(s.x - sh.x) > 22.f || std::fabs(s.y - sh.y) > 22.f) continue;
        s.on = false;
        if (--sh.hp <= 0) {
            sh.alive = false;
            events.destroyed = true;
            fx.Sound(sfx::destroyed);
            arcade::Burst(g.sparks, g.now, sh.x, sh.y, 7, 0, 3.14f, 150, true, random, "*+x");
        } else {
            sh.flashUntil = elapsed + 90u;
            fx.Sound(sfx::impact);
            arcade::Burst(g.sparks, g.now, s.x, s.y, 3, 1.57f, 1.3f, 95, false, random);
        }
        return true;
    }
    // 2. Breakable Stagger Shield barrier
    if (st.active && st.move == SentryMove::Shield && !st.beamFired && st.shieldHp > 0) {
        if (std::fabs(s.x - core.x) <= 68.f && std::fabs(s.y - (core.y + 42.f)) <= 16.f) {
            s.on = false;
            st.shieldFlashUntil = elapsed + 95u;
            if (--st.shieldHp <= 0) {
                st.active = false;
                st.braced = false;
                st.guides = {};
                st.stunUntil = elapsed + 1450u;
                st.anchorX = core.x;
                st.burstLeft = 0;
                st.nextBurst = st.stunUntil + 500u;
                g.nextSpecial = st.stunUntil + 950u;
                fx.Sound(sfx::blast);
                fx.shake.Kick(g.now, 0, 6.5f, 220);
                g.flashUntil = elapsed + 170u;
                arcade::Burst(g.sparks, g.now, core.x, core.y + 38.f, 14, 0, 3.14f, 220, true, random, "/-x*+"); // shield shards
            } else {
                fx.Sound(sfx::blocked);
                arcade::Burst(g.sparks, g.now, s.x, core.y + 42.f, 4, 1.57f, 1.4f, 110, false, random);
            }
            return true;
        }
    }
    return false;
}

// How many drones HIVE's next launch of `phase` puts out: Firewall, Hex Cluster, Hornet Dive,
// Relay Net, Swarm Ring. The comb shows them loaded in its bays before the launch.
inline int HiveAmmo(const Game& g, int phase)
{
    const bool angry = g.hull * 2 <= g.maxHull;
    switch (phase % 5) {
    case 0: return (g.level >= 2 || angry) ? 2 : 1;
    case 1: return (std::min)(4, 2 + (g.level >= 2 ? 1 : 0) + ((g.level >= 4 || angry) ? 1 : 0));
    case 2: return (std::min)(6, 3 + g.level / 2 + (angry ? 1 : 0));
    case 3: return (g.level >= 2 || angry) ? 3 : 2;
    default: return (std::min)(5, 3 + g.level / 2 + (angry ? 1 : 0));
    }
}

// The bay drone `slot` of the next launch leaves from. A Firewall leaves on its own side.
inline int HiveBayOf(const Game& g, int phase, int slot)
{
    if (phase % 5 == 0) return (slot ? -g.hand : g.hand) > 0 ? 1 : 2;
    return kHiveBayOrder[slot % 6];
}

inline void LaunchHiveSpecial(Game& g, unsigned elapsed)
{
    auto& h = g.hive;
    const auto& core = g.enemies[0];
    const bool angry = g.hull * 2 <= g.maxHull;
    const int phase = h.cycle % 5;
    const int count = HiveAmmo(g, phase);
    const auto bayX = [&](int i) { return core.x + HiveBayX(HiveBayOf(g, phase, i)); };
    const auto bayY = [&](int i) { return core.y + HiveBayY(HiveBayOf(g, phase, i)); };
    ++h.cycle;
    if (phase == 0) {
        // Upgraded Firewall drones
        g.feedback.Sound(sfx::launch);
        for (int i = 0; i < count; ++i) {
            const float side = i ? -g.hand : g.hand;
            const float x = bayX(i), y = bayY(i);
            g.walls[i] = {true, elapsed, side, x, y, x, y};
        }
        g.hand = -g.hand;
    } else if (phase == 1) {
        // Hex Cluster: 2-4 pods that burst into 6-way hexagonal rings unless destroyed.
        g.feedback.Sound(sfx::launch);
        const unsigned fuse = 1350 - 95 * g.level - (angry ? 90 : 0);
        h.pods = {};
        for (int i = 0; i < count; ++i) {
            const float u = count == 1 ? 0.5f : static_cast<float>(i) / static_cast<float>(count - 1);
            const float px = 140.f + u * (kWidth - 280.f);
            const float py = 285.f + 46.f * (i % 2);
            h.pods[i] = {true, bayX(i), bayY(i), py, elapsed + fuse + 160u * i, bayX(i), px, elapsed};
        }
    } else if (phase == 2) {
        // Hornet Dive: 3-6 fast drones arc out and dive sequentially at the player.
        g.feedback.Sound(sfx::launch);
        const unsigned step = 250 - 18 * g.level;
        h.hornets = {};
        for (int i = 0; i < count; ++i) {
            const float u = count == 1 ? 0.5f : static_cast<float>(i) / static_cast<float>(count - 1);
            const float hx = 100.f + u * (kWidth - 200.f);
            const float hy = 230.f + 45.f * std::sin(u * 3.141593f);
            h.hornets[i] = {true, bayX(i), bayY(i), bayX(i), bayY(i), hx, hy, 0,
                            elapsed, elapsed + 640 + step * i, false};
        }
    } else if (phase == 3) {
        // Relay Net: 2-3 drones link with golden beams and fire a synchronized cross-volley.
        g.feedback.Sound(sfx::charge);
        const unsigned fireIn = 1080 - 65 * g.level;
        h.relays = {};
        for (int i = 0; i < count; ++i) {
            const float u = count == 1 ? 0.5f : static_cast<float>(i) / static_cast<float>(count - 1);
            const float rx = 160.f + u * (kWidth - 320.f);
            const float ry = 318.f + (i == 1 && count == 3 ? 34.f : 0.f);
            h.relays[i] = {true, bayX(i), bayY(i), bayX(i), bayY(i), rx, ry,
                           elapsed, elapsed + fireIn, false};
        }
    } else {
        // Swarm Ring: 3-5 orbital guard drones that shield Hive and peel off to dive.
        g.feedback.Sound(sfx::launch);
        h.orbiters = {};
        for (int i = 0; i < count; ++i) {
            const float ang = 6.283185f * static_cast<float>(i) / static_cast<float>(count);
            h.orbiters[i] = {true, ang, core.x + 26.f * std::cos(ang), core.y + 17.f * std::sin(ang), false, 0, 0, elapsed};
        }
        h.nextPeel = elapsed + 780 - 50 * g.level;
    }
}

template<class Random>
inline void Special(Game& g, unsigned elapsed, Random& random)
{
    if (elapsed >= g.nextSpecial) {
        // COIL finishes a move and brings both hands home before the next one.
        if (g.boss == Boss::Coil) {
            if (g.coil.staggered(elapsed)) {
                g.nextSpecial = g.coil.staggerUntil + 220;
                return;
            }
            const unsigned readyAt = CoilMoveEnd(g) + kCoilRest;
            if (g.specialAt && elapsed < readyAt) {
                g.nextSpecial = readyAt;
                return;
            }
        }
        g.specialAt = elapsed;
        const bool angry = g.hull * 2 <= g.maxHull;
        const unsigned period = g.boss == Boss::Hive
            ? 2750 - 100 * g.level - (angry ? 180 : 0)
            : 2600;
        g.nextSpecial = elapsed + period;

        if (g.boss == Boss::Hive) {
            LaunchHiveSpecial(g, elapsed);
        } else if (g.boss == Boss::Coil) {
            auto& c = g.coil;
            const auto& core = g.enemies[0];
            g.feedback.Sound(sfx::charge);
            const int phase = c.cycle++ % 4;
            if (phase == 0) {
                c.move = CoilMove::Slam;
                g.hand = -g.hand;
                g.fistSpent = false;
                g.fistX = std::clamp(g.ship, kFistRadius, kWidth - kFistRadius);
                c.anchorX = std::clamp(g.fistX, 130.f, kWidth - 130.f);
                c.punchesLeft = 1;
            } else if (phase == 1) {
                c.move = CoilMove::Clap;
                c.anchorX = std::clamp(core.x, 220.f, kWidth - 220.f);
                c.clapCount = ClapCount(g.level);
                c.clapLastFlash = -1;
                c.clapAngry = angry;
                unsigned mask = 0;
                bool in = true;
                for (int i = 0; i < c.clapCount; ++i) {
                    if (in) mask |= (1u << i);
                    in = (i % 2 == 0) ? !in : (random(3) != 0 ? !in : in);
                }
                c.clapMask = mask;
                c.punchesLeft = 0;
            } else if (phase == 2) {
                c.move = CoilMove::DoubleHammer;
                c.anchorX = std::clamp(core.x, 220.f, kWidth - 220.f);
                c.hammerOffset = (g.level >= 3 && random(2) == 0) ? (random(2) ? 26.f : -26.f) : 0.f;
                c.punchesLeft = 0;
            } else {
                c.move = CoilMove::Haymaker;
                c.sweepDir = -c.sweepDir;
                g.hand = c.sweepDir > 0 ? -1.f : 1.f;
                c.anchorX = c.sweepDir > 0 ? kWidth - 170.f : 170.f;
                c.lastSweepSpark = 0;
                c.punchesLeft = 0;
            }
            c.moveEnd = CoilMoveEnd(g);
            g.nextSpecial = c.moveEnd + kCoilRest;
        }
    }
}

inline void UpdateWalls(Game& g, unsigned elapsed)
{
    const bool angry = g.hull * 2 <= g.maxHull;
    for (int i = 0; i < 2; ++i) {
        auto& wall = g.walls[i];
        if (!wall.alive) continue;
        const unsigned age = elapsed - wall.born;
        const unsigned delay = i * 260;
        const float progress = (std::min)(1.f, static_cast<float>(age) / kWallAim);
        wall.x = wall.originX + wall.side * 114 * progress;
        wall.y = wall.originY + (326 + i * 48 - wall.originY) * progress;
        if (age >= kWallAim + delay && !wall.locked) {
            g.feedback.Sound(sfx::lock);
            wall.locked = true;
            wall.lock = g.ship;
        }
        if (age >= kWallFire + delay && !wall.fired) {
            wall.fired = true;
            if (g.level >= 2 || angry) {
                Launch(g, wall.x, wall.y + 11, wall.lock - 44.f, g.skill.speed);
                Launch(g, wall.x, wall.y + 11, wall.lock + 44.f, g.skill.speed);
            } else {
                Launch(g, wall.x, wall.y + 11, wall.lock, g.skill.speed);
            }
        }
        if (age >= kWallFire + delay + 320) wall.alive = false;
    }
}

template<class Random>
bool UpdateHiveExtras(Game& g, unsigned elapsed, float dt, Random& random)
{
    auto& h = g.hive;
    auto& fx = g.feedback;
    const auto& core = g.enemies[0];
    bool hit = false;

    // 1. Hex Cluster pods
    for (auto& p : h.pods) {
        if (!p.alive) continue;
        p.y = (std::min)(p.targetY, p.y + 240.f * dt);
        const float out = (std::min)(1.f, static_cast<float>(elapsed - p.born) / 420.f);
        p.x = p.originX + (p.targetX - p.originX) * out * out * (3 - 2 * out);
        if (elapsed >= p.burstAt) {
            p.alive = false;
            fx.Sound(sfx::blast);
            const float spd = g.skill.speed * (0.95f + 0.04f * g.level);
            for (int k = 0; k < 6; ++k) {
                const float ang = 0.523599f + k * 1.047198f; // 30 deg + k * 60 deg
                Fire(g.hostile, p.x, p.y, std::cos(ang) * spd, std::sin(ang) * spd);
            }
            arcade::Burst(g.sparks, g.now, p.x, p.y, 6, 0, 3.14f, 130, true, random);
        }
    }

    // 2. Hornet Dive
    for (auto& ho : h.hornets) {
        if (!ho.alive) continue;
        if (!ho.diving) {
            const float u = (std::min)(1.f, static_cast<float>(elapsed - ho.born) / 480.f);
            ho.x = ho.originX + (ho.holdX - ho.originX) * u;
            ho.y = ho.originY + (ho.holdY - ho.originY) * u;
            if (elapsed >= ho.diveAt) {
                ho.diving = true;
                ho.targetX = g.ship;
                fx.Sound(sfx::swing);
            }
        } else {
            const float spd = g.skill.speed * (1.42f + 0.05f * g.level);
            const float rem = (std::max)(20.f, kDeck - ho.y);
            const float dx = (ho.targetX - ho.x) * spd / rem;
            ho.x += std::clamp(dx, -spd * 1.3f, spd * 1.3f) * dt;
            ho.y += spd * dt;
            if (std::fabs(ho.y - kDeck) <= 18.f && g.Crosses(ho.x, 22.f)) {
                ho.alive = false;
                hit = true;
            } else if (ho.y > kHeight - 8.f) {
                ho.alive = false;
            }
        }
    }

    // 3. Relay Net
    for (auto& r : h.relays) {
        if (!r.alive) continue;
        const float u = (std::min)(1.f, static_cast<float>(elapsed - r.born) / 460.f);
        r.x = r.originX + (r.targetX - r.originX) * u;
        r.y = r.originY + (r.targetY - r.originY) * u;
        if (!r.fired && elapsed >= r.fireAt) {
            r.fired = true;
            fx.Sound(sfx::volley);
            const float spd = g.skill.speed * (1.08f + 0.04f * g.level);
            Launch(g, r.x, r.y + 12, g.ship, spd);
            Launch(g, r.x, r.y + 12, g.ship + (r.x < kWidth / 2 ? 96.f : -96.f), spd);
        }
        if (elapsed >= r.fireAt + 340) r.alive = false;
    }

    // 4. Swarm Ring orbiters
    const float rot = (2.1f + 0.25f * g.level) * dt;
    bool anyOrbiting = false;
    for (auto& o : h.orbiters) {
        if (!o.alive) continue;
        if (!o.diving) {
            anyOrbiting = true;
            o.angle += rot;
            // The ring opens from the bays (radius 30%) to its full orbit in 360 ms.
            const float out = (std::min)(1.f, static_cast<float>(elapsed - o.born) / 360.f);
            const float r = 0.3f + 0.7f * out * out * (3 - 2 * out);
            o.x = core.x + 86.f * r * std::cos(o.angle);
            o.y = core.y + 56.f * r * std::sin(o.angle);
        } else {
            o.x += o.dx * dt;
            o.y += o.dy * dt;
            if (std::fabs(o.y - kDeck) <= 18.f && g.Crosses(o.x, 21.f)) {
                o.alive = false;
                hit = true;
            } else if (o.y > kHeight - 8.f || o.x < 6.f || o.x > kWidth - 6.f) {
                o.alive = false;
            }
        }
    }
    if (anyOrbiting && elapsed >= h.nextPeel) {
        for (auto& o : h.orbiters) {
            if (!o.alive || o.diving) continue;
            o.diving = true;
            const float spd = g.skill.speed * (1.28f + 0.05f * g.level);
            const float rem = (std::max)(20.f, kDeck - o.y);
            o.dx = (g.ship - o.x) * spd / rem;
            o.dy = spd;
            fx.Sound(sfx::swing);
            h.nextPeel = elapsed + 620 - 45 * g.level;
            break;
        }
    }
    return hit;
}

template<class Random>
bool HitHiveAdds(Game& g, Shot& s, Events& events, Random& random)
{
    auto& h = g.hive;
    auto& fx = g.feedback;
    auto maybeDrop = [&](float x, float y) {
        ++h.addKills;
        if (!g.drop.on && h.dropCycle != h.cycle && h.addKills % 3 == 0) {
            h.dropCycle = h.cycle;
            g.drop = {true, g.shields < kShields, x, y};
        }
    };
    for (auto& wall : g.walls) {
        if (!wall.alive || std::fabs(s.x - wall.x) > 22 || std::fabs(s.y - wall.y) > 17) continue;
        wall.alive = s.on = false;
        fx.Sound(sfx::destroyed);
        fx.shake.Kick(g.now, wall.side * 2, 1, 110);
        events.destroyed = true;
        arcade::Burst(g.sparks, g.now, wall.x, wall.y, 5, 0, 3.14f, 120, true, random);
        maybeDrop(wall.x, wall.y);
        return true;
    }
    for (auto& p : h.pods) {
        if (!p.alive || std::fabs(s.x - p.x) > 20 || std::fabs(s.y - p.y) > 20) continue;
        p.alive = s.on = false;
        fx.Sound(sfx::destroyed);
        events.destroyed = true;
        arcade::Burst(g.sparks, g.now, p.x, p.y, 6, 0, 3.14f, 130, true, random);
        maybeDrop(p.x, p.y);
        return true;
    }
    for (auto& ho : h.hornets) {
        if (!ho.alive || std::fabs(s.x - ho.x) > 18 || std::fabs(s.y - ho.y) > 18) continue;
        ho.alive = s.on = false;
        fx.Sound(sfx::destroyed);
        events.destroyed = true;
        arcade::Burst(g.sparks, g.now, ho.x, ho.y, 5, 0, 3.14f, 120, true, random);
        maybeDrop(ho.x, ho.y);
        return true;
    }
    for (auto& r : h.relays) {
        if (!r.alive || std::fabs(s.x - r.x) > 22 || std::fabs(s.y - r.y) > 18) continue;
        r.alive = s.on = false;
        fx.Sound(sfx::destroyed);
        events.destroyed = true;
        arcade::Burst(g.sparks, g.now, r.x, r.y, 6, 0, 3.14f, 130, true, random);
        maybeDrop(r.x, r.y);
        return true;
    }
    for (auto& o : h.orbiters) {
        if (!o.alive || std::fabs(s.x - o.x) > 19 || std::fabs(s.y - o.y) > 19) continue;
        o.alive = s.on = false;
        fx.Sound(sfx::destroyed);
        events.destroyed = true;
        arcade::Burst(g.sparks, g.now, o.x, o.y, 5, 0, 3.14f, 120, true, random);
        maybeDrop(o.x, o.y);
        return true;
    }
    return false;
}

// A fork deliberately leaves a gap where the ship was when the warning began.
template <class Aim>
void Targets(const Game& g, Aim&& aim)
{
    if (g.attacker < 0) return;
    const auto& d = g.enemies[g.attacker];
    if (d.kind == Kind::Fork) {
        const float gap = 96.f - 10 * g.level;
        aim(g.lock - gap);
        aim(g.lock + gap);
    } else {
        for (int j = -g.spread; j <= g.spread; ++j) aim(g.lock + 118.f * j);
    }
}

// Independent attack clock for Elite ships so they pressure the player alongside normal drones.
inline void UpdateElites(Game& g, unsigned elapsed, float dt)
{
    const unsigned age = elapsed - g.waveAt;
    for (auto& d : g.enemies) {
        if (!d.alive || !IsElite(d.kind)) continue;
        if (d.kind == Kind::Vortex) d.orbitAngle += (3.8f + 0.35f * g.level) * dt;
        if (d.kind == Kind::Aegis && d.shield == 0 && d.shieldAt && age >= d.shieldAt) {
            d.shield = 2 + g.level / 2;
            d.shieldAt = 0;
        }
        const unsigned warnMs = 460 - 25 * g.level;
        if (!d.aiming && age + warnMs >= d.nextAttack) {
            d.aiming = true;
            d.warningAt = elapsed;
            d.dualAim = false;
            g.feedback.Sound(sfx::target);
            if (d.kind == Kind::Pincer) {
                const bool moving = std::fabs(g.velocity) >= 75.f;
                const float lead = std::clamp(g.velocity * 0.24f, -120.f, 120.f);
                if (!moving) {
                    d.lock = g.ship;
                } else {
                    d.dualAim = true;
                    const float gap = 74.f - 5.f * g.level;
                    d.lock = std::clamp(g.ship + lead - gap, kMargin, kWidth - kMargin);
                    d.lock2 = std::clamp(g.ship + lead + gap, kMargin, kWidth - kMargin);
                }
            } else {
                d.lock = g.ship;
            }
        }
        if (age < d.nextAttack) continue;
        const float y = d.y + 24.f;
        const float spd = g.skill.speed * (1.02f + 0.04f * g.level);
        if (d.kind == Kind::Vortex) {
            const int n = 2 + (g.level >= 2 ? 1 : 0);
            for (int k = 0; k < n; ++k) {
                const float ph = d.orbitAngle + k * (6.283185f / n);
                const float sx = d.x + 28.f * std::cos(ph);
                const float sy = d.y + 18.f * std::sin(ph);
                Launch(g, sx, sy, d.lock + (k - (n - 1) * 0.5f) * 90.f, spd * 0.94f,
                       false, false, false, true, ph);
            }
        } else if (d.kind == Kind::Pincer) {
            const unsigned bWarn = 480 - 30 * g.level;
            const int owner = static_cast<int>(&d - g.enemies.data());
            if (d.dualAim) {
                AddBeam(g, d.x - 14, y, d.lock, 20.f, elapsed, bWarn, 165, 0, 0, owner);
                AddBeam(g, d.x + 14, y, d.lock2, 20.f, elapsed, bWarn, 165, 0, 0, owner);
            } else {
                AddBeam(g, d.x, y, d.lock, 24.f, elapsed, bWarn, 165, 0, 0, owner);
            }
        } else if (d.kind == Kind::Seeker) {
            const int n = g.level >= 3 ? 2 : 1;
            for (int k = 0; k < n; ++k) {
                const float off = n == 1 ? 0.f : (k ? 70.f : -70.f);
                Launch(g, d.x + off * 0.25f, y, g.ship + off, spd * 0.92f, false, false, true);
            }
        } else if (d.kind == Kind::Aegis) {
            const int half = g.level >= 3 ? 2 : 1;
            for (int j = -half; j <= half; ++j) {
                Launch(g, d.x, y, d.lock + j * 98.f, spd);
            }
        }
        d.aiming = false;
        d.nextAttack = age + 2350 - 170 * g.level;
    }
}

// Flash the firing node and mark its aim on the deck before launching.
// Killing a marked drone cancels that attack.
template <class Random>
void Attack(Game& g, unsigned elapsed, Random& random)
{
    const bool boss = g.wave == 3;
    if (boss && (g.boss == Boss::Raster || g.boss == Boss::Coil || g.boss == Boss::Sentry)) return;
    if (boss && g.boss == Boss::Arachnid && elapsed < g.spider.clearAt) {
        // An independent lock-on volley would plug the holes while the last fan is in flight.
        g.nextAttack = g.spider.clearAt + 400;
        return;
    }
    if (boss && g.boss == Boss::Glitch) { GlitchAttack(g, elapsed); return; }
    if (g.attacker < 0 && elapsed + 400 >= g.nextAttack) {
        const int first = boss ? 0 : static_cast<int>(random(kWaveSlots));
        for (int i = 0; i < (boss ? 1 : kWaveSlots); ++i) {
            const int node = boss ? 0 : (first + i) % kWaveSlots;
            const auto& d = g.enemies[node];
            if (!d.alive || d.destination >= 0 || (!boss && IsElite(d.kind)) ||
                (d.kind == Kind::Miner && g.mine.on)) continue;
            g.attacker = node;
            g.feedback.Sound(sfx::target);
            g.lock = d.kind == Kind::Predictor ? Lead(g) : d.kind == Kind::Miner ? d.x : g.ship;
            g.warningAt = elapsed;
            const bool fan = boss && (g.salvo % 2 == 1 || g.hull * 2 <= g.maxHull);
            g.spread = fan ? g.skill.fan / 2 : 0;
            if (!boss && g.enemies[node].kind == Kind::Diver) g.enemies[node].diveAt = elapsed;
            if (!boss && g.wave == 2 && g.level >= 2 && g.enemies[node].kind == Kind::Scout) g.spread = 1;
            // Keep the two web openings readable.
            if (boss && g.boss == Boss::Arachnid) g.spread = (std::min)(1, g.spread);
            break;
        }
        // Retry after a blink or a live mine temporarily blocked the only shooter.
        if (g.attacker < 0) g.nextAttack = elapsed + 520;
    }
    if (g.attacker >= 0 && !boss && g.enemies[g.attacker].kind == Kind::Miner) g.lock = g.enemies[g.attacker].x;
    if (elapsed < g.nextAttack) return;
    if (g.attacker >= 0) {
        const auto& node = g.enemies[g.attacker];
        if (node.alive) {
            if (boss) ++g.salvo;
            const float y = node.y + (boss ? 36 : 13);
            const float speed = g.skill.speed * (boss ? 1.12f : node.kind == Kind::Diver ? 1.3f : 1.f);
            if (!boss && node.kind == Kind::Miner) {
                g.mine = {true, node.x, y};
                g.feedback.Sound(sfx::tick);
            } else if (!boss && node.kind == Kind::Bouncer) {
                // Bank off the nearer side wall onto the spot it marked, as its guide shows.
                Launch(g, node.x, y, BankShot(node.x, y, g.lock).mirror, speed, false, true);
            } else if (!boss && node.kind == Kind::Splitter) {
                Launch(g, node.x, y, g.lock, speed * 0.92f, true);
            } else if (!boss && node.kind == Kind::Railer) {
                AddBeam(g, node.x, y, g.lock, 15.f + 2.f * g.level, elapsed, 520 - 30 * g.level, 145,
                        0, 0, g.attacker);
            } else {
                Targets(g, [&](float x) { Launch(g, node.x, y, x, speed); });
            }
        }
    }
    g.attacker = -1;
    g.nextAttack = elapsed + (boss ? g.skill.interval * 4 / 5 : g.skill.interval);
}

// Apply the boss profile only on entry. All three waves use the lock's original skill.
// Profiles are calibrated on full rounds, from Very Easy through Very Hard.
constexpr Skill BossSkill(Boss boss, int level)
{
    constexpr Skill sentry[] = {
        {620, 365, 1.30f, 52, 7}, {590, 375, 1.36f, 65, 7}, {580, 385, 1.44f, 66, 7},
        {570, 395, 1.46f, 67, 7}, {540, 405, 1.54f, 68, 7}
    };
    constexpr Skill hive[] = {
        {660, 330, 1.30f, 44, 5}, {632, 340, 1.34f, 48, 5}, {604, 346, 1.40f, 52, 5},
        {570, 360, 1.47f, 54, 5}, {568, 370, 1.50f, 56, 5}
    };
    constexpr Skill coil[] = {
        {680, 320, 1.38f, 46, 5}, {660, 329, 1.40f, 52, 5}, {640, 338, 1.42f, 58, 5},
        {640, 347, 1.47f, 64, 5}, {600, 356, 1.47f, 70, 5}
    };
    constexpr Skill spider[] = {
        {680, 328, 1.20f, 43, 3}, {660, 333, 1.25f, 43, 3}, {640, 339, 1.26f, 43, 3},
        {620, 344, 1.30f, 44, 3}, {600, 350, 1.45f, 46, 5}
    };
    constexpr int rasterHull[] = {34, 34, 38, 42, 42};
    constexpr float rasterDrift[] = {1.25f, 1.30f, 1.35f, 1.40f, 1.45f};
    constexpr int glitchHull[] = {17, 20, 23, 27, 31};
    Skill skill = kSkills[level];
    switch (boss) {
    case Boss::Sentry: return sentry[level];
    case Boss::Hive: return hive[level];
    case Boss::Coil: return coil[level];
    case Boss::Arachnid: return spider[level];
    case Boss::Raster:
        skill.drift = rasterDrift[level];
        skill.hull = rasterHull[level];
        break;
    case Boss::Glitch:
        skill.hull = glitchHull[level];
        break;
    }
    return skill;
}

// Direct boss starts and the last drone kill share the same round-relative clocks.
inline void EnterStage(Game& g, int wave, unsigned elapsed)
{
    g.wave = wave;
    g.waveAt = elapsed;
    g.attacker = -1;
    g.nextAttack = elapsed + 970;
    g.mine = {};
    g.beams = {};
    if (g.wave < 3) {
        g.feedback.Sound(sfx::wave);
        EnterWave(g.enemies, g.waves[g.wave], g.level);
    } else {
        g.feedback.Sound(sfx::boss);
        g.enemies = {};
        g.enemies[0].alive = true;
        g.skill = BossSkill(g.boss, g.level);
        g.maxHull = g.hull = g.skill.hull;
        g.hostile = {};
        g.hive = {};
        g.spider = {};
        g.shocks = {};
        g.walls = {};
        g.sentry = {};
        g.sentry.turretAim = kWidth / 2;
        g.sentry.nextBurst = elapsed + 750;
        g.coil = {};
        g.coil.poiseMax = 8 + g.level;
        g.nextSpecial = elapsed + (g.boss == Boss::Sentry ? 1650 : 670);
        if (g.boss == Boss::Raster) {
            g.raster.next = elapsed + 980 - 110 * g.level;
        } else if (g.boss == Boss::Glitch) {
            g.feedback.Sound(sfx::glitch);
            g.enemies[1].alive = true;
            g.enemies[2].alive = true;
            auto& z = g.glitch;
            z.hpMax = z.hp[0] = z.hp[1] = g.level == 0 ? 8 : 9;
            z.guard = GuardHealth(g.level);
            GlitchLink(g, elapsed + 600);
        }
    }
    Formation(g, elapsed);
}

constexpr unsigned kShotInterval = 155;

template<class Random>
Game Start(unsigned now, int level, Boss boss, Random&& random, bool bossOnly = false)
{
    Game game{};
    game.start = game.now = now;
    game.level = std::clamp(level, 0, 4);
    game.skill = kSkills[game.level];
    game.boss = boss;
    if (!bossOnly) game.waves = PlanWaves(game.level, random);
    if (boss == Boss::Raster) Shuffle(game.raster.order, random);
    if (bossOnly) {
        EnterStage(game, 3, 0);
        game.nextShot = kShotInterval;
    } else {
        EnterWave(game.enemies, game.waves[0], game.level);
        Formation(game, 0);
    }
    return game;
}

// Clip the relative ship/shot segment to the time the shot overlaps the deck.
inline bool ShotContact(const Game& g, float x, float y, const Shot& s)
{
    constexpr float halfY = 14.5f;
    float a = 0, b = 1;
    if (s.y == y) {
        if (std::fabs(y - kDeck) > halfY) return false;
    } else {
        const float t0 = (kDeck - halfY - y) / (s.y - y);
        const float t1 = (kDeck + halfY - y) / (s.y - y);
        a = (std::max)(0.f, (std::min)(t0, t1));
        b = (std::min)(1.f, (std::max)(t0, t1));
        if (a > b) return false;
    }
    const float start = x - g.previousShip, change = s.x - g.ship - start;
    const float left = start + a * change, right = start + b * change;
    return (std::min)(left, right) <= 15.5f && (std::max)(left, right) >= -15.5f;
}

template <class Random>
void Tick(Game& g, unsigned elapsed, unsigned slice, float target, Events& events, Random& random, bool relative)
{
    auto& fx = g.feedback;
    const unsigned previous = elapsed - slice;
    const float dt = static_cast<float>(slice) * .001f;
    const bool boss = g.wave == 3;
    if (!boss) {
        Phase(g.enemies, g.attacker, elapsed - g.waveAt);
        UpdateElites(g, elapsed, dt);
    }
    Formation(g, elapsed);
    g.previousShip = g.ship;
    const float webSlow = InWeb(g, elapsed, g.ship) ? 0.38f : 1.f;
    const float travel = kShipSpeed * webSlow * dt;
    if (relative) {
        const float urgency = std::clamp(std::fabs(g.mouseLead) / 24.f, 0.f, 1.f);
        const float rate = kMinMouseRate + (kMaxMouseRate - kMinMouseRate) * urgency;
        const float step = std::clamp(g.mouseLead * (1.f - std::exp(-rate * dt)), -travel, travel);
        const float next = std::clamp(g.ship + step, kMargin, kWidth - kMargin);
        g.mouseLead -= (next - g.ship);
        g.ship = next;
        if (std::fabs(g.mouseLead) < 0.05f) {
            g.ship = std::clamp(g.ship + g.mouseLead, kMargin, kWidth - kMargin);
            g.mouseLead = 0;
        } else if ((g.ship <= kMargin && g.mouseLead < 0) ||
                   (g.ship >= kWidth - kMargin && g.mouseLead > 0)) {
            g.mouseLead = 0;
        }
    } else {
        g.ship += std::clamp((std::clamp(target, kMargin, kWidth - kMargin) - g.ship) *
                             (1 - std::exp(-40 * webSlow * dt)), -travel, travel);
    }
    // Smoothed velocity is only for enemies predicting a shot.
    g.velocity += ((g.ship - g.previousShip) / dt - g.velocity) * (1 - std::exp(-12 * dt));
    if (elapsed >= g.nextShot) {
        if (Fire(g.shots, g.ship, kDeck - 18, 0, -1080) && !g.glitch.stunned(elapsed))
            fx.Sound(elapsed < g.boostUntil ? sfx::rapid : sfx::shot);
        g.nextShot = elapsed + (elapsed < g.boostUntil ? 80 : kShotInterval);
    }
    const bool glitch = boss && g.boss == Boss::Glitch;
    bool hit = false;
    auto& mine = g.mine;
    if (boss) {
        if (g.boss == Boss::Raster) {
            hit = UpdateRaster(g.raster, elapsed, g.level, g.hull * 2 <= g.maxHull, g.ship, g.previousShip,
                               g.sparks, g.now, random, fx);
        } else if (glitch) {
            const auto& z = g.glitch;
            if (z.linked() && !z.merged() && previous + 570 < z.mergeAt && elapsed + 570 >= z.mergeAt)
                fx.Sound(sfx::charge);
            if (!z.linked() && z.stunned(previous) && !z.stunned(elapsed)) {
                fx.Sound(sfx::rage);
                fx.shake.Kick(g.now, 3, -2, 150);
                g.flashUntil = elapsed + 135;
            }
            Overload(g, elapsed);
            if (g.winner) return;
            MoveGuard(g, dt);
            GlitchClones(g, elapsed, random);
        } else if (g.boss == Boss::Arachnid) {
            hit |= UpdateArachnid(g, elapsed, previous, dt, random);
        } else if (g.boss == Boss::Sentry) {
            hit |= UpdateSentry(g, elapsed, dt, random);
        } else {
            Special(g, elapsed, random);
            if (g.boss == Boss::Hive) {
                UpdateWalls(g, elapsed);
                hit |= UpdateHiveExtras(g, elapsed, dt, random);
            }
            if (g.boss == Boss::Coil && g.specialAt && previous >= g.specialAt && !g.coil.staggered(elapsed)) {
                auto& c = g.coil;
                if (c.move == CoilMove::Slam) {
                    const auto before = Punch(g, previous), after = Punch(g, elapsed);
                    if (before.extension == 0 && after.extension > 0) fx.Sound(sfx::swing);
                    if (!before.down && after.down) {
                        fx.Sound(sfx::slam);
                        fx.shake.Kick(g.now, 0, 6, 205);
                        arcade::Burst(g.sparks, g.now, g.fistX, kDeck + 8, 9, -1.57f, 1.45f, 220, false, random, "01*");
                        // Spawn twin short-range shockwaves bursting outward from the fist impact!
                        const float spd = 260.f + 20.f * g.level;
                        const unsigned dur = 300 + 20 * g.level;
                        g.shocks[0] = {true, g.fistX - kFistRadius * 0.5f, -spd, elapsed + dur};
                        g.shocks[1] = {true, g.fistX + kFistRadius * 0.5f, spd, elapsed + dur};
                    }
                    // Rapid 1-2 follow-up punch
                    if (before.down && !after.down && c.punchesLeft > 0) {
                        --c.punchesLeft;
                        g.specialAt = elapsed;
                        g.hand = -g.hand;
                        g.fistSpent = false;
                        g.fistX = std::clamp(g.ship, kFistRadius, kWidth - kFistRadius);
                        c.anchorX = std::clamp(g.fistX, 130.f, kWidth - 130.f);
                        c.moveEnd = CoilMoveEnd(g);
                        g.nextSpecial = c.moveEnd + kCoilRest;
                        fx.Sound(sfx::charge);
                    }
                } else if (c.move == CoilMove::Clap) {
                    const auto cl = CoilClap(g, elapsed);
                    if (cl.active && cl.hot) {
                        if (c.clapLastFlash != cl.index) {
                            c.clapLastFlash = cl.index;
                            fx.Sound(sfx::beam);
                            fx.shake.Kick(g.now, 0, 4.5f, 150);
                            if (cl.inward) {
                                arcade::Burst(g.sparks, g.now, cl.center, kDeck + 8, 10, -1.57f, 1.55f, 230, false, random, "01*");
                            } else {
                                arcade::Burst(g.sparks, g.now, (cl.center - cl.halfSpan) * 0.5f, kDeck + 8, 6, -1.57f, 1.45f, 220, false, random, "01*");
                                arcade::Burst(g.sparks, g.now, (cl.center + cl.halfSpan + kWidth) * 0.5f, kDeck + 8, 6, -1.57f, 1.45f, 220, false, random, "01*");
                            }
                        }
                        if (cl.inward) {
                            if (g.Crosses(cl.center, cl.halfSpan)) hit = true;
                        } else {
                            const float lo = (std::min)(g.previousShip, g.ship);
                            const float hi = (std::max)(g.previousShip, g.ship);
                            if (lo <= cl.center - cl.halfSpan || hi >= cl.center + cl.halfSpan) hit = true;
                        }
                    }
                } else if (c.move == CoilMove::DoubleHammer) {
                    const auto before = CoilHammer(g, previous), after = CoilHammer(g, elapsed);
                    if (before.extension == 0 && after.extension > 0) fx.Sound(sfx::swing);
                    if (!before.down && after.down) {
                        fx.Sound(sfx::slam);
                        fx.shake.Kick(g.now, 0, 7, 220);
                        arcade::Burst(g.sparks, g.now, after.leftX, kDeck + 8, 8, -1.57f, 1.45f, 225, false, random, "01*");
                        arcade::Burst(g.sparks, g.now, after.rightX, kDeck + 8, 8, -1.57f, 1.45f, 225, false, random, "01*");
                        // Outward shockwaves punish hiding at the walls; courage corridor between fists stays safe!
                        const float spd = 290.f + 22.f * g.level;
                        const unsigned dur = 440 + 30 * g.level;
                        g.shocks[0] = {true, after.leftX - kFistRadius * 0.5f, -spd, elapsed + dur};
                        g.shocks[1] = {true, after.rightX + kFistRadius * 0.5f, spd, elapsed + dur};
                    }
                    if (after.down && (g.Crosses(after.leftX, kFistRadius) || g.Crosses(after.rightX, kFistRadius)))
                        hit = true;
                } else if (c.move == CoilMove::Haymaker) {
                    const auto before = CoilHaymaker(g, previous), after = CoilHaymaker(g, elapsed);
                    if (!before.sweeping && after.sweeping) {
                        fx.Sound(sfx::swing);
                        fx.shake.Kick(g.now, c.sweepDir * 4.f, 4.5f, 175);
                        arcade::Burst(g.sparks, g.now, after.startX, kDeck + 8, 9, -1.57f, 1.4f, 220, false, random, "01*");
                        c.lastSweepSpark = elapsed;
                    }
                    if (after.sweeping) {
                        if (elapsed >= c.lastSweepSpark + 55) {
                            c.lastSweepSpark = elapsed;
                            arcade::Burst(g.sparks, g.now, after.fistX, kDeck + 8, 3, -1.57f - c.sweepDir * 0.45f, 0.9f, 190, false, random, "01*");
                        }
                        if (g.Crosses(after.fistX, kFistRadius)) hit = true;
                    }
                }
            }
        }
    } else if (mine.on) {
        mine.y = (std::min)(kDeck - 78, mine.y + dt * 210);
        if (!mine.burstAt && mine.y >= kDeck - 78) mine.burstAt = elapsed + 850;
        if (mine.burstAt && elapsed >= mine.burstAt) {
            if (previous < mine.burstAt) {
                fx.Sound(sfx::blast);
                fx.shake.Kick(g.now, 0, 2.5f, 130);
            }
            mine.on = elapsed < mine.burstAt + 155;
            hit = mine.on && g.Crosses(mine.x, kBlast);
        }
    }

    // Update Coil shockwaves
    for (auto& sw : g.shocks) {
        if (!sw.on) continue;
        sw.x += sw.dx * dt;
        if (elapsed >= sw.endAt || sw.x < kMargin || sw.x > kWidth - kMargin) {
            sw.on = false;
            continue;
        }
        if (g.Crosses(sw.x, 20.f)) {
            sw.on = false;
            hit = true;
        }
    }

    // Update BeamStrikes (Railer, Pincer, Sentry Prism Cross)
    for (auto& b : g.beams) {
        if (!b.on) continue;
        if (elapsed >= b.endAt) {
            b.on = false;
            continue;
        }
        if (b.owner >= 0) {
            const auto& d = g.enemies[b.owner];
            if (!d.alive) {
                b.on = false;
                continue;
            }
            b.fromX = d.x + b.offX;
            b.fromY = d.y + b.offY;
        }
        if (elapsed >= b.fireAt) {
            if (!b.fired) {
                b.fired = true;
                fx.Sound(sfx::beam);
                arcade::Burst(g.sparks, g.now, b.toX, kDeck + 10, 7, -1.57f, 1.2f, 220, false, random, "01*");
            }
            if (g.Crosses(b.toX, b.radius)) hit = true;
        }
    }

    // Player shots vs adds, elites, drones, bosses
    for (auto& s : g.shots) {
        if (!s.on) continue;
        s.y += s.dy * dt;
        if (s.y < 44) { s.on = false; continue; }
        if (mine.on && (!mine.burstAt || elapsed < mine.burstAt) &&
            std::fabs(s.x - mine.x) <= 21 && std::fabs(s.y - mine.y) <= 18) {
            mine.on = s.on = false;
            fx.Sound(sfx::destroyed);
            fx.shake.Kick(g.now, 1, 2, 115);
            events.destroyed = true;
            arcade::Burst(g.sparks, g.now, mine.x, mine.y, 5, 0, 3.14f, 100, true, random);
            continue;
        }
        if (boss && g.boss == Boss::Hive && HitHiveAdds(g, s, events, random)) continue;
        if (boss && g.boss == Boss::Arachnid && HitArachnidAdds(g, s, events, random)) continue;
        if (boss && g.boss == Boss::Sentry && HitSentryAdds(g, s, elapsed, events, random)) continue;
        if (glitch && BlockShot(g, s, elapsed, events, random)) continue;
        for (int i = 0; i < (boss ? (glitch ? 3 : 1) : kWaveSlots); ++i) {
            auto& d = g.enemies[i];
            const bool elite = !boss && IsElite(d.kind);
            const float half = !boss ? (elite ? 38.f : 26.5f) : glitch && i ? 47.f : 64.f;
            const float vert = boss ? 41.f : (elite ? 26.f : 19.f);
            if (!d.alive || d.destination >= 0 || std::fabs(s.x - d.x) > half ||
                std::fabs(s.y - d.y) > vert) continue;
            s.on = false;
            if (boss) {
                if (!g.glitch.stunned(elapsed)) fx.Sound(sfx::impact);
                if (glitch) HitGlitch(g, g.glitch.merged() ? 0 : i, elapsed, events);
                else DamageCore(g, elapsed);
                arcade::Burst(g.sparks, g.now, s.x, s.y, d.alive ? 2 : 9, 1.57f, 1.4f, 95, false, random);
                if (g.winner) return;
                if (g.boss == Boss::Coil && CoilWindupActive(g, elapsed) && g.coil.poiseMax > 0) {
                    if (++g.coil.poise >= g.coil.poiseMax) {
                        g.coil.poise = 0;
                        g.coil.staggerUntil = elapsed + 2200;
                        g.coil.anchorX = d.x;
                        g.coil.moveEnd = 0;
                        g.specialAt = 0;
                        g.shocks = {};
                        g.nextSpecial = g.coil.staggerUntil + 220;
                        fx.Sound(sfx::blast);
                        fx.shake.Kick(g.now, 0, 7, 240);
                        g.flashUntil = elapsed + 180;
                        arcade::Burst(g.sparks, g.now, d.x, d.y + 10, 14, 0, 3.14f, 220, true, random, "01*");
                    }
                }
            } else {
                // Aegis front barrier absorbs shots before HP
                if (d.kind == Kind::Aegis && d.shield > 0) {
                    if (--d.shield == 0) {
                        d.shieldAt = (elapsed - g.waveAt) + 4600;
                        fx.Sound(sfx::blast);
                    } else {
                        fx.Sound(sfx::blocked);
                    }
                    arcade::Burst(g.sparks, g.now, s.x, d.y + 18, 4, 1.57f, 1.4f, 110, false, random);
                    break;
                }
                if (--d.hp > 0) {
                    fx.Sound(sfx::impact);
                    arcade::Burst(g.sparks, g.now, s.x, s.y, 3, 1.57f, 1.3f, 95, false, random);
                    break;
                }
                d.alive = false;
                events.destroyed = true;
                ++g.kills;
                fx.Sound(sfx::destroyed);
                fx.shake.Kick(g.now, d.x < g.ship ? 1.f : -1.f, elite ? 3.f : 1.5f, elite ? 140 : 100);
                if (g.attacker == i) {
                    g.attacker = -1;
                    g.nextAttack = elapsed + g.skill.interval;
                }
                arcade::Burst(g.sparks, g.now, d.x, d.y, elite ? 11 : 7, 0, 3.14f, elite ? 175.f : 134.f, true, random);
                if ((elite || g.kills % 3 == 0) && !g.drop.on)
                    g.drop = {true, g.shields < kShields && (elite || g.kills % 6 == 0), d.x, d.y};
            }
            break;
        }
    }
    if (!boss && std::none_of(g.enemies.begin(), g.enemies.end(), [](const Drone& d) { return d.alive; })) {
        EnterStage(g, g.wave + 1, elapsed);
        if (g.wave == 3) events.boss = true;
    } else {
        Attack(g, elapsed, random);
    }
    if (glitch) hit |= GlitchWings(g, elapsed, random);
    auto& drop = g.drop;
    if (drop.on) {
        drop.y += 195 * dt;
        if (std::fabs(drop.y - kDeck) < 22 && g.Crosses(drop.x, 32)) {
            if (drop.repair) g.shields = (std::min)(kShields, g.shields + 1);
            else g.boostUntil = elapsed + 3800;
            events.pickup = true;
            fx.Sound(drop.repair ? sfx::repair : sfx::boost);
            drop.on = false;
        } else if (drop.y > kHeight - 12) drop.on = false;
    }
    const bool punched = !g.fistSpent && Punch(g, elapsed).down && g.Crosses(g.fistX, kFistRadius);
    hit |= punched;
    if (hit && g.boss == Boss::Coil && g.coil.move == CoilMove::Slam && elapsed >= g.safeUntil) g.fistSpent = true;
    for (auto& s : g.hostile) {
        if (!s.on) continue;
        const float beforeX = s.x, beforeY = s.y;
        if (s.homing && s.y < 430.f) {
            const float desired = std::clamp((g.ship - s.x) * 1.45f, -230.f, 230.f);
            const float maxTurn = (290.f + 35.f * g.level) * dt;
            s.dx += std::clamp(desired - s.dx, -maxTurn, maxTurn);
        }
        if (s.swirl) {
            s.swirlPhase += 8.2f * dt;
            s.x += (s.dx + std::cos(s.swirlPhase) * 135.f) * dt;
        } else {
            s.x += s.dx * dt;
        }
        s.y += s.dy * dt;
        if (s.bouncer && (s.x <= kBounceWall || s.x >= kWidth - kBounceWall)) {
            s.x = std::clamp(s.x, kBounceWall, kWidth - kBounceWall);
            s.dx = -s.dx;
            s.bouncer = false;
        }
        if (s.fracture && s.y >= 382) {
            const float dest = s.x + s.dx * (kDeck - s.y) / s.dy;
            const float x = s.x, y = s.y, speed = s.dy;
            s.on = false;
            Launch(g, x, y, dest - 78, speed);
            Launch(g, x, y, dest + 78, speed);
            continue;
        }
        if (s.x < 5 || s.x > kWidth - 5 || s.y > kHeight - 5) { s.on = false; continue; }
        if (hit || elapsed < g.safeUntil || !ShotContact(g, beforeX, beforeY, s)) continue;
        s.on = false;
        hit = true;
    }
    if (hit && elapsed >= g.safeUntil) {
        events.hit = true;
        fx.Sound(sfx::shieldHit);
        if (punched) fx.shake.Kick(g.now, 2, 8, 250);
        else fx.shake.Kick(g.now, g.shields == 2 ? -5.f : 5.f, 3, 240);
        g.safeUntil = elapsed + 1050;
        arcade::Burst(g.sparks, g.now, g.ship, kDeck, 8, -1.57f, 1.7f, 160, true, random);
        if (--g.shields == 0) { g.winner = 2; return; }
    }
}

// Substeps keep a fast shot from crossing a drone between frames.
template <class Random>
Events Step(Game& g, unsigned now, float target, Random&& random, bool relative = false)
{
    if (!relative) g.mouseLead = 0;
    Events events{};
    g.feedback.BeginFrame();
    while (g.now != now && !g.winner) {
        const auto slice = (std::min)(now - g.now, 8u);
        g.now += slice;
        const float dt = static_cast<float>(slice) * 0.001f;
        arcade::StepSparks(g.sparks, g.now, dt, 74);
        Tick(g, g.now - g.start, slice, target, events, random, relative);
        if (g.winner) {
            events.over = true;
            g.overAt = g.now;
            const bool won = g.winner == 1;
            g.feedback.shake.Kick(g.now, 6, won ? 8.f : -8.f, 355);
            g.feedback.Sound(won ? sfx::meltdown : sfx::powerDown);
            arcade::Burst(g.sparks, g.now, won ? g.enemies[0].x : g.ship, won ? g.enemies[0].y : kDeck,
                          22, 0, 3.14f, 280, true, random);
        }
    }
    if (g.winner) {
        arcade::StepSparks(g.sparks, now, static_cast<float>(now - g.now) * 0.001f, 74);
        g.now = now;
    }
    return events;
}

template <class Random>
Events StepMouse(Game& g, unsigned now, float dx, Random&& random)
{
    if (!std::isfinite(dx) || now == g.now) dx = 0;
    if (dx != 0) {
        // Cancel stale lead on intentional reversals so the ship never coasts in the old direction.
        if (dx * g.mouseLead < 0) {
            if (std::fabs(dx) >= kReversalSnap) g.mouseLead = 0;
            else g.mouseLead *= 0.5f;
        }
        g.mouseLead += dx;
    }
    const float minLead = (std::max)(kMargin - g.ship, -kMaxMouseLead);
    const float maxLead = (std::min)((kWidth - kMargin) - g.ship, kMaxMouseLead);
    g.mouseLead = std::clamp(g.mouseLead, minLead, maxLead);
    return Step(g, now, 0.f, random, true);
}

} // namespace sector
