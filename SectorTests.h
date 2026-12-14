#pragma once

#include "SectorView.h"
#include <cassert>
#include <cstdio>
#include <random>

template <class Random>
sector::Game SectorFight(sector::Boss boss, int level, unsigned arrival, Random& random)
{
    using namespace sector;
    auto g = Start(0, level, boss, random);
    g.wave = 2;
    g.now = arrival - 8;
    g.nextShot = 60000;
    g.kills = kWaveSlots * 3 - 1;
    for (auto& d : g.enemies) d.alive = false;
    auto& last = g.enemies[0];
    last.alive = true;
    last.kind = Kind::Scout;
    last.hp = last.maxHp = 1;
    Formation(g, arrival);
    Fire(g.shots, last.x, last.y, 0, -810);
    Fire(g.hostile, g.ship, kDeck, 0, 0);
    const auto event = Step(g, arrival, g.ship, random);
    assert(event.boss && event.destroyed && !event.hit && !g.hostile[0].on);
    assert(g.waveAt == arrival && g.wave == 3 && g.hull == g.skill.hull && g.kills == kWaveSlots * 3);
    g.drop = {};
    return g;
}

inline void TestSectorBossStart()
{
    using namespace sector;
    std::mt19937 rng(65);
    auto roll = [&](std::size_t n) { return rng() % n; };
    constexpr unsigned start = 0xFFFFFF00u;
    const auto sameSkill = [](const Skill& a, const Skill& b) {
        return a.interval == b.interval && a.speed == b.speed && a.drift == b.drift &&
               a.hull == b.hull && a.fan == b.fan;
    };
    for (int level = 0; level < 5; ++level) for (int id = 0; id < kBossCount; ++id) {
        const auto boss = static_cast<Boss>(id);
        assert(sameSkill(Start(start, level, boss, roll).skill, kSkills[level]));
        auto g = Start(start, level, boss, roll, true);
        const auto normal = SectorFight(boss, level, 10000, roll);
        assert(sameSkill(g.skill, normal.skill) && sameSkill(g.skill, BossSkill(boss, level)));
        if (level) assert(g.hull >= BossSkill(boss, level - 1).hull);
        assert(g.wave == 3 && g.waveAt == 0 && g.start == start && g.now == start);
        assert(!g.kills && !g.drop.on && !g.boostUntil && g.shields == kShields);
        assert(g.hull == normal.hull && g.maxHull == g.hull && g.level == level);
        assert(g.nextAttack == normal.nextAttack - normal.waveAt);
        assert(g.nextSpecial == normal.nextSpecial - normal.waveAt);
        for (int i = 0; i < kWaveSlots; ++i) {
            assert(g.enemies[i].alive == normal.enemies[i].alive);
            assert(g.enemies[i].x == normal.enemies[i].x && g.enemies[i].y == normal.enemies[i].y);
        }
        if (boss == Boss::Glitch) {
            assert(g.glitch.guard == GuardHealth(level) && g.glitch.sniper.start == 600);
            assert(g.glitch.mergeAt == normal.glitch.mergeAt - normal.waveAt);
        }
        if (boss == Boss::Raster) assert(g.raster.next == normal.raster.next - normal.waveAt);
        const auto frame = View(g, kWidth, kHeight, "WIN", "LOSE");
        assert(frame.front[0].text == BossName(boss));
        assert(!Step(g, start + 1200u, g.ship, roll).boss && g.wave == 3 && !g.kills);
    }
}

inline void TestSectorAttacks()
{
    using namespace sector;
    unsigned rolls = 0;
    auto random = [&](std::size_t n) { return rolls++ % n; };
    for (const auto boss : {Boss::Sentry, Boss::Hive, Boss::Coil, Boss::Raster, Boss::Glitch, Boss::Arachnid}) {
        assert(PickBoss(0, random) == boss);
        assert(PickBoss(static_cast<int>(boss) + 1, random) == boss);
    }
    assert(rolls == kBossCount);
    auto g = Start(0, 2, Boss::Hive, random);
    g.wave = 2;
    g.waveAt = 12000;
    g.waves[2].slots[0] = Kind::Fork;
    g.waves[2].slots[1] = Kind::Diver;
    EnterWave(g.enemies, g.waves[2], g.level);
    Formation(g, 12000);
    g.nextAttack = 12400;
    rolls = 0;
    Attack(g, 12000, random);
    Attack(g, 12400, random);
    const auto landing = [](const Shot& s) { return s.x + s.dx * (kDeck - s.y) / s.dy; };
    assert(g.hostile[0].on && g.hostile[1].on && !g.hostile[2].on);
    assert(landing(g.hostile[0]) < g.lock - 40 && landing(g.hostile[1]) > g.lock + 40);
    Attack(g, g.nextAttack - 400, random);
    Formation(g, g.nextAttack);
    assert(g.attacker == 1 && g.enemies[1].y > 320);
    Attack(g, g.nextAttack, random);
    assert(g.hostile[2].dy > g.skill.speed);

    {
        // A bouncer banks off the nearer wall onto the spot its guide marked.
        auto b = Start(0, 2, Boss::Hive, random);
        b.wave = 2;
        b.waveAt = 12000;
        b.waves[2].slots.fill(Kind::Bouncer);
        EnterWave(b.enemies, b.waves[2], b.level);
        Formation(b, 12000);
        b.nextAttack = 12400;
        Attack(b, 12000, random);
        assert(b.attacker >= 0);
        const auto& d = b.enemies[b.attacker];
        const auto bank = BankShot(d.x, d.y + 13, b.lock);
        Attack(b, 12400, random);
        const auto& s = b.hostile[0];
        assert(s.on && s.bouncer);
        const float wallY = s.y + (bank.wallX - s.x) * s.dy / s.dx;
        const float lands = bank.wallX - s.dx * (kDeck - wallY) / s.dy;
        assert(std::fabs(wallY - bank.wallY) < 0.5f && std::fabs(lands - b.lock) < 0.5f);
        assert(wallY > d.y && wallY < kDeck);
    }
    {
        // A railer's beam leaves its muzzle wherever the railer has moved, and dies with it.
        auto r = Start(0, 2, Boss::Hive, random);
        r.wave = 2;
        r.waveAt = 12000;
        r.nextShot = 60000;
        r.waves[2].slots.fill(Kind::Railer);
        EnterWave(r.enemies, r.waves[2], r.level);
        Formation(r, 12000);
        r.nextAttack = 12400;
        Attack(r, 12000, random);
        const int owner = r.attacker;
        Attack(r, 12400, random);
        const auto& beam = r.beams[0];
        assert(beam.on && beam.owner == owner);
        const float startX = beam.fromX;
        r.now = 12400;
        r.nextAttack = 60000;
        Step(r, 12700, r.ship, random);
        const auto& d = r.enemies[owner];
        assert(beam.on && std::fabs(beam.fromX - (d.x + beam.offX)) < 0.01f && std::fabs(beam.fromX - startX) > 1.f);
        r.enemies[owner].alive = false;
        Step(r, 12708, r.ship, random);
        assert(!beam.on);
    }

    const auto fight = [&](Boss boss) {
        auto game = SectorFight(boss, 4, 9304, random);
        game.nextAttack = 40000;
        return game;
    };
    // SENTRY: Prism Cross, Ricochet Volley (braced), Interceptable Mortar, and breakable Stagger Shield.
    g = fight(Boss::Sentry);
    // Phase 0: Prism Cross
    Step(g, g.nextSpecial + 16, g.ship, random);
    assert(g.sentry.active && g.sentry.move == SentryMove::PrismCross && !g.sentry.braced);
    assert(g.beams[0].on && g.beams[1].on);
    // Phase 1: Ricochet Volley (braced + bank-shot guides)
    g.beams = {};
    g.sentry.active = false;
    g.nextSpecial = g.now - g.start;
    Step(g, g.now + 240, g.ship, random);
    assert(g.sentry.active && g.sentry.move == SentryMove::Ricochet && g.sentry.braced);
    assert(g.sentry.guides[0].on && g.sentry.guides[1].on);
    // Phase 2: Interceptable Mortar (shots damage & destroy falling shells)
    g.sentry.guides = {};
    g.sentry.active = false;
    g.nextSpecial = g.now - g.start;
    Step(g, g.now + 16, g.ship, random);
    assert(g.sentry.active && g.sentry.move == SentryMove::Mortar && g.sentry.shells[0].alive);
    {
        auto& sh = g.sentry.shells[0];
        const int startHp = sh.hp;
        Fire(g.shots, sh.x, sh.y + 8.f, 0, -1080);
        Step(g, g.now + 8, g.ship, random);
        assert(sh.hp == startHp - 1);
        while (sh.alive) {
            Fire(g.shots, sh.x, sh.y + 8.f, 0, -1080);
            Step(g, g.now + 8, g.ship, random);
        }
        assert(!sh.alive);
    }
    // Phase 3: Stagger Shield (hits shrink beam radius; breaking shield stuns Sentry!)
    g.sentry.shells = {};
    g.sentry.active = false;
    g.nextSpecial = g.now - g.start;
    Step(g, g.now + 16, g.ship, random);
    assert(g.sentry.active && g.sentry.move == SentryMove::Shield && g.sentry.braced && g.sentry.shieldHp > 0);
    {
        const auto& core = g.enemies[0];
        const float fullRad = g.sentry.shieldBeamRadius();
        Fire(g.shots, core.x, core.y + 42.f, 0, -1080);
        Step(g, g.now + 8, g.ship, random);
        assert(g.hull == g.maxHull && g.sentry.shieldBeamRadius() < fullRad);
        while (g.sentry.shieldHp > 0) {
            Fire(g.shots, core.x, core.y + 42.f, 0, -1080);
            Step(g, g.now + 8, g.ship, random);
        }
        assert(g.sentry.stunned(g.now - g.start) && !g.sentry.active);
    }

    // HIVE: Firewall first, then Hex Cluster, Hornet Dive, Relay Net, Swarm Ring.
    g = fight(Boss::Hive);
    Step(g, g.waveAt + 1600, g.ship, random);
    assert(g.walls[0].locked && g.walls[1].locked);
    Fire(g.shots, g.walls[0].x, g.walls[0].y, 0, -810);
    assert(Step(g, g.now + 8, g.ship, random).destroyed);
    assert(!g.walls[0].alive && g.kills == kWaveSlots * 3 && !g.drop.on);
    Step(g, g.waveAt + 2000, kMargin, random);
    assert(g.walls[1].fired && g.hostile[0].on && g.hostile[1].on);

    // COIL: Pure melee brawler — Slam, Thunder Clap, Double Hammer, Haymaker + Poise stagger.
    g = fight(Boss::Coil);
    assert(ClapCount(0) == 3 && ClapCount(4) == 5);
    Step(g, g.waveAt + 1100, g.ship, random);
    assert(Punch(g, g.now).aiming && g.shields == 3);
    assert(Step(g, g.waveAt + 1350, g.ship, random).hit && Punch(g, g.now).down);
    assert(g.shocks[0].on && g.shocks[1].on);
    assert(!Step(g, g.waveAt + 2200, kMargin, random).hit && g.shields == 2);
    // Advance past follow-up punch into Thunder Clap.
    for (int i = 0; i < 4 && g.coil.move != CoilMove::Clap; ++i) {
        const unsigned busy = CoilMoveEnd(g);
        Step(g, g.nextSpecial + 16, kWidth / 2, random);
        assert(g.coil.move != CoilMove::Clap || g.specialAt >= busy + kCoilRest);
    }
    assert(g.coil.move == CoilMove::Clap && CoilClap(g, g.now).active);
    {
        // Palm Clap (inward) hits center; Backhand Clap (!inward) is safe under COIL and hits outside.
        g.coil.clapMask = 0b01u; // clap 0 inward, clap 1 outward
        g.coil.poise = 0;
        const unsigned warn = ClapWarn(g.level, g.coil.clapAngry);
        const unsigned step = ClapStep(g.level, g.coil.clapAngry);
        const unsigned at = g.specialAt;
        g.shields = 3;
        g.safeUntil = 0;
        const float cx = g.coil.anchorX;
        assert(Step(g, at + warn + 20, cx, random).hit && g.shields == 2);
        // Next clap is outward: standing directly under COIL is safe!
        Step(g, at + step, cx, random);
        g.safeUntil = 0;
        Step(g, at + step + warn + 20, cx, random);
        assert(g.shields == 2);
    }
    // Advance to Double Hammer and verify courage corridor is safe while fists are lethal.
    g.coil.poise = 0;
    g.safeUntil = 60000;
    Step(g, g.nextSpecial + 16, kMargin, random);
    assert(g.coil.move == CoilMove::DoubleHammer && CoilHammer(g, g.now).active);
    {
        const auto h = CoilHammer(g, g.now);
        const unsigned landAt = g.specialAt + HammerWarn(g.level) + kHammerDrop + 16;
        g.shields = 3;
        g.safeUntil = 0;
        Step(g, landAt, h.corridorX, random);
        assert(g.shields == 3 && g.shocks[0].on && g.shocks[1].on);
    }
    // Advance to Haymaker and verify Poise knockdown interrupts windup.
    Step(g, g.nextSpecial + 16, kWidth / 2, random);
    assert(g.coil.move == CoilMove::Haymaker && CoilHaymaker(g, g.now).active && CoilWindupActive(g, g.now));
    {
        g.coil.poise = g.coil.poiseMax - 1;
        const auto& bossCore = g.enemies[0];
        Fire(g.shots, bossCore.x, bossCore.y + 20, 0, -810);
        Step(g, g.now + 16, bossCore.x, random);
        assert(g.coil.staggered(g.now) && g.specialAt == 0);
    }

    // ARACHNID: Web AoE slows player + Cocoons + Leg Slams scaling 2..5.
    g = fight(Boss::Arachnid);
    g.safeUntil = 60000;
    Step(g, g.nextSpecial + 16, g.ship, random);
    assert(g.spider.webs[0].on && InWeb(g, g.now, g.spider.webs[0].x));
    Step(g, g.nextSpecial + 16, g.ship, random);
    assert(g.spider.cocoons[0].alive);
    Step(g, g.nextSpecial + 16, g.ship, random);
    int slamCount = 0;
    for (const auto& sl : g.spider.slams) if (sl.on) ++slamCount;
    assert(slamCount == 5); // level 4 -> 5 leg slams!

    // Stress the longest hose, fan, bonus, full projectile pools and HUD together.
    g = fight(Boss::Coil);
    g.attacker = 0;
    g.lock = g.ship;
    g.spread = 1;
    g.boostUntil = g.now + 500;
    g.drop = {true, true, 100, 200};
    for (auto& s : g.hostile) s.on = true;
    for (auto& s : g.shots) s.on = true;
    const auto frame = View(g, kWidth, kHeight, "WIN", "LOSE");
    assert(!frame.boxes.back().on && !frame.beams.back().on && !frame.front.back().on);
}

inline void TestSectorWaves()
{
    using namespace sector;
    std::mt19937 rng(2612);
    auto roll = [&](std::size_t n) { return rng() % n; };
    std::array<bool, 6> seen{};
    for (int level = 0; level < 5; ++level) for (int run = 0; run < 60; ++run) {
        const auto plan = PlanWaves(level, roll);
        std::array<bool, 6> shapes{};
        for (int i = 0; i < 3; ++i) {
            const auto shape = static_cast<int>(plan[i].shape);
            assert(!shapes[shape]);
            seen[shape] = shapes[shape] = true;
        }
    }
    assert(std::count(seen.begin(), seen.end(), true) == 6);

    auto g = Start(0, 2, Boss::Glitch, roll);
    for (auto& d : g.enemies) d.alive = false;
    auto& d = g.enemies[0];
    d.alive = true;
    d.kind = Kind::Predictor;
    d.hp = d.maxHp = 1;
    g.velocity = 300;
    Attack(g, 1150, roll);
    const float target = g.lock;
    assert(target > g.ship);
    g.velocity = -300;
    Attack(g, 1550, roll);
    assert(g.lock == target && g.hostile[0].on);
    g.hostile = {};
    d.kind = Kind::Miner;
    g.nextAttack = 400;
    Attack(g, 400, roll);
    assert(g.mine.on && !g.hostile[0].on);
    Fire(g.shots, g.mine.x, g.mine.y, 0, -810);
    assert(Step(g, 8, g.ship, roll).destroyed && !g.mine.on && !g.kills);
    g.mine = {true, g.ship, kDeck - 64, 24};
    assert(!Step(g, 16, g.ship, roll).hit);
    assert(Step(g, 24, g.ship, roll).hit && g.shields == 2);
    assert(!Step(g, 200, g.ship, roll).hit && !g.mine.on);
    d.kind = Kind::Phaser;
    d.phaseAt = 210;
    Step(g, 216, g.ship, roll);
    assert(d.destination == 1);
    Fire(g.shots, d.x, d.y, 0, -810);
    g.nextAttack = 224;
    Step(g, 224, g.ship, roll);
    assert(d.alive && g.attacker < 0 && !g.hostile[0].on && g.shots[0].on);
    Step(g, 840, g.ship, roll);
    assert(d.lane == 1 && d.destination < 0);

    // No clock-driven timeout loss even after 60 seconds!
    g = Start(0, 4, Boss::Raster, roll);
    g.nextShot = g.safeUntil = 120000;
    for (unsigned t = 40; t <= 60000; t += 40) {
        assert(!Step(g, t, g.ship, roll).boss);
        assert(g.wave == 0 && !g.kills && !g.winner);
        for (const auto& drone : g.enemies)
            assert(drone.alive && drone.y < kDeck - 80);
    }
    for (int wave = 0; wave < 3; ++wave) {
        for (auto& drone : g.enemies) {
            drone.kind = Kind::Scout;
            drone.hp = drone.maxHp = 1;
            drone.shield = 0;
            drone.destination = -1;
            drone.diveAt = 0;
        }
        Formation(g, g.now);
        for (const auto& drone : g.enemies) Fire(g.shots, drone.x, drone.y, 0, -810);
        auto e = Step(g, g.now + 8, g.ship, roll);
        assert(e.destroyed && e.boss == (wave == 2) && g.wave == wave + 1);
        assert(g.waveAt == g.now && g.kills == kWaveSlots * g.wave && !g.mine.on);
    }
    assert(g.raster.next == g.waveAt + 540 && !g.raster.active);
    Step(g, g.raster.next, g.ship, roll);
    assert(g.raster.active && g.raster.start == g.now);
}

inline void TestGlitchWings()
{
    using namespace sector;
    std::mt19937 rng(28);
    auto roll = [&](std::size_t n) { return rng() % n; };
    for (int level = 0; level < 5; ++level) {
        auto g = SectorFight(Boss::Glitch, level, 10000, roll);
        auto& z = g.glitch;
        const auto& s = z.sniper;
        const auto& b = z.bomb;
        const float centre = g.ship;
        Step(g, g.now + 120, kMargin, roll);
        assert(g.ship + kGuardHalf < z.guardX && z.guardX < centre);
        Step(g, g.waveAt + 800, kMargin, roll);
        assert(s.tracking && s.aim == g.ship && g.attacker == 0);
        const auto trace = View(g, kWidth, kHeight, "W", "L");
        assert(std::any_of(trace.front.begin(), trace.front.end(), [](const auto& glyph) {
            return glyph.on && glyph.text == "TRACE";
        }));
        for (auto mode : {BurstMode::Fan, BurstMode::Fracture}) {
            auto charging = g;
            charging.glitch.mode = mode;
            const auto frame = View(charging, kWidth, kHeight, "W", "L");
            int sights = 0;
            for (const auto& beam : frame.beams) if (beam.on && beam.length > 220) {
                assert(beam.rgb == kGold);
                ++sights;
            }
            assert(sights == 1);
        }
        Step(g, g.waveAt + 1120, 215, roll);
        assert(!s.tracking && s.fire > g.now && !s.fired && s.aim > kMargin);
        const auto lock = View(g, kWidth, kHeight, "W", "L");
        assert(std::any_of(lock.front.begin(), lock.front.end(), [](const auto& glyph) {
            return glyph.on && glyph.text == "LOCK";
        }));
        const float locked = s.aim;
        // Breaking the guard mid-lock must not erase the shot or restart TRACE.
        {
            auto mid = g;
            auto& link = mid.glitch;
            link.guard = 1;
            Shot shot{true,link.guardX,kGuardY};
            Events e;
            assert(BlockShot(mid,shot,mid.now,e,roll));
            assert(link.sniper.fire == s.fire + 160 && link.sniper.aim == locked);
            assert(link.mergeAt == z.mergeAt + 160 && link.bomb.start == b.start + 160);
            assert(link.attacks == 1 && mid.hostile[0].on);
            Step(mid,link.sniper.fire - 1,locked,roll);
            assert(!link.sniper.fired && mid.shields == kShields);
            assert(Step(mid,link.sniper.fire,locked,roll).hit && link.sniper.fired);
        }
        auto dodge = g;
        Step(dodge, s.fire + 190, kWidth - kMargin, roll);
        assert(dodge.shields == kShields && !dodge.glitch.sniper.active());
        Step(g, s.fire - 1, locked, roll);
        assert(s.aim == locked && !s.fired && g.hostile[0].on);
        g.sparks = {};
        assert(Step(g, s.fire, locked, roll).hit && s.fired && g.shields == 2);
        Step(g, s.fire + 70, locked, roll);
        assert(g.sparks.next == 20 && g.shields == 2);
        for (int i = 0; i < 12; ++i) {
            const auto& spark = g.sparks.items[i];
            assert(spark.speedY < 0 && (spark.glyph == '0' || spark.glyph == '1'));
        }

        g = SectorFight(Boss::Glitch, level, 10000, roll);
        Fire(g.hostile, centre, kGuardY - 3, 0, 210);
        Fire(g.shots, centre + kGuardHalf + 1, kGuardY + 6, 0, -810);
        for (int hp = GuardHealth(level); hp; --hp) {
            assert(z.guard == hp && !b.impact);
            Fire(g.shots, centre, kGuardY + 6, 0, -810);
            assert(Step(g, g.now + 8, centre, roll).destroyed == (hp == 1));
            assert(!g.shots[1].on && g.shots[0].on);
        }
        assert(!z.guard && z.hp[1] == z.hpMax && z.breakUntil == g.now + 160);
        assert(g.hostile[0].on && !b.impact && !s.active());
        Step(g, z.breakUntil - 1, centre, roll);
        assert(g.attacker < 0 && !s.active() && !b.impact);
        g.safeUntil = b.start;
        Step(g, b.start + 8, centre, roll);
        assert(b.impact > g.now && b.target == centre && !s.active());
        Step(g, b.impact - 1, centre, roll);
        assert(g.shields == 3 && !s.active());
        auto away = g;
        away.ship = kMargin;
        assert(!Step(away, b.impact, kMargin, roll).hit);
        assert(Step(g, b.impact, centre, roll).hit && g.shields == 2);
        Events e;
        while (z.hp[1]) HitGlitch(g, 2, g.now, e);
        assert(!b.impact && !s.active() && z.linked() && z.stunnedUntil == g.now + kGlitchTiming[level].wingStun);
        while (z.hp[0]) HitGlitch(g, 1, g.now, e);
        assert(!s.active() && z.stunned(g.now) && !z.cloneAt);

        // Verify RAGE Desync Clones activate and render cleanly
        g.safeUntil = 60000;
        Step(g, z.stunnedUntil + 370 + g.skill.interval * 65 / 100, centre, roll);
        assert(z.attacks == 2 && z.cloneAt == z.restAt + kGlitchTiming[level].beforeClones);
        Step(g, z.cloneAt + 16, centre, roll);
        assert(z.cloning(g.now));
        const auto cf = View(g, kWidth, kHeight, "W", "L");
        assert(!cf.boxes.back().on && !cf.beams.back().on && !cf.front.back().on);
    }
}

inline void TestGlitchRhythm()
{
    using namespace sector;
    std::mt19937 rng(33);
    auto roll = [&](std::size_t n) { return rng() % n; };
    for (int level = 0; level <= 4; ++level) {
        auto g = SectorFight(Boss::Glitch, level, 10000, roll);
        auto& z = g.glitch;
        // The fan brackets every pulse shot. Only the two easiest locks leave the edges open.
        std::array<float, 12> pulse{};
        int count = 0;
        z.mode = BurstMode::Pulse;
        GlitchTargets(g, [&](float x) { pulse.at(count++) = x; });
        assert(count == (level < 2 ? 10 : 12));
        int index = 0;
        float previous = 0;
        z.mode = BurstMode::Fan;
        GlitchTargets(g, [&](float x) {
            if (!index) assert((x > kMargin) == (level < 2));
            else assert(previous < pulse.at(index - 1) && pulse.at(index - 1) < x);
            previous = x;
            ++index;
        });
        assert(index == count + 1 && (previous < kWidth - kMargin) == (level < 2));
        g.safeUntil = 60000;
        z.guard = 0;
        const auto clear = [&] {
            return g.attacker < 0 && !z.sniper.active() && !z.bomb.impact &&
                std::none_of(g.hostile.begin(),g.hostile.end(),[](const auto& s) {
                    return s.on && s.y < kDeck + 15;
                });
        };
        for (int cycle = 0; cycle < 2; ++cycle) {
            unsigned laser = 0, bomb = 0, shots = 0, windows[2]{};
            const unsigned start = g.now;
            while (!z.merged() && g.now < start + 8000) {
                const auto before = z;
                const int attacker = g.attacker;
                Step(g,g.now + 8,460,roll);
                laser += !before.sniper.fired && z.sniper.fired;
                bomb += !before.bomb.impact && z.bomb.impact;
                shots += attacker == 0 && g.attacker == -1;
                assert(!(z.sniper.active() && z.bomb.impact));
                if (z.restAt && g.now >= z.restAt) {
                    assert(clear() && shots && shots <= 2);
                    windows[shots-1] += 8;
                }
            }
            assert(z.merged() && laser == 1 && bomb == 1 && shots == 2);
            const auto& timing = kGlitchTiming[level];
            assert(windows[0] + 16 >= timing.afterPulse && windows[0] <= timing.afterPulse + 24);
            assert(windows[1] + 16 >= timing.beforeFold && windows[1] <= timing.beforeFold + 24);
            const auto hp = g.hull;
            Step(g,z.mergedAt + 2680,460,roll);
            assert(!z.merged() && hp - g.hull == 3);
        }
        Events e;
        const unsigned nextFold = z.mergeAt;
        while (z.hp[0]) HitGlitch(g,1,g.now,e);
        Step(g,z.stunnedUntil - 1,460,roll);
        assert(z.linked() && !z.sniper.active() && !z.bomb.impact && g.attacker < 0);
        assert(z.mergeAt == nextFold + kGlitchTiming[level].wingStun);
        while (z.hp[1]) HitGlitch(g,2,g.now,e);
        for (unsigned pair = 1; pair <= 2; ++pair) {
            const unsigned start = g.now;
            while (!z.cloneAt && g.now < start + 6000) Step(g,g.now + 8,460,roll);
            assert(z.cloneAt && z.attacks == 2*pair && z.cloneAt == z.restAt + kGlitchTiming[level].beforeClones);
            Step(g,z.restAt,460,roll);
            assert(clear());
            Step(g,z.cloneAt,460,roll);
            assert(z.cloning(g.now) && clear());
            Step(g,z.cloneUntil,460,roll);
            assert(z.cloneFired && !z.cloneAt && g.attacker < 0 && z.attacks == 2*pair);
            assert(g.nextAttack == z.restAt + kGlitchTiming[level].afterClones + 360);
            Step(g,z.restAt,460,roll);
            assert(clear());
            Step(g,z.restAt + kGlitchTiming[level].afterClones - 1,460,roll);
            assert(clear());
        }
        g = SectorFight(Boss::Glitch,level,10000,roll);
        g.safeUntil = 60000;
        // The operator missed its bomb slot while guarding. No late shot in the rest.
        Step(g,z.bomb.start + 16,460,roll);
        assert(!z.bomb.start && !z.bomb.impact);
        Step(g,z.mergeAt + 144,460,roll);
        z.guard = 1;
        Shot s{true,z.guardX,kGuardY};
        const float fold = z.fold(g.now);
        assert(BlockShot(g,s,g.now,e,roll));
        Step(g,z.breakUntil - 1,460,roll);
        assert(z.merged() && z.fold(g.now) == fold && !z.volley && clear());
        Step(g,z.mergedAt + 2680,460,roll);
        assert(!z.merged() && g.hull == g.maxHull - 3);
    }
}

inline void TestSectorNewBosses()
{
    using namespace sector;
    std::mt19937 rng(26);
    auto roll = [&](std::size_t n) { return rng() % n; };
    auto fight = [&](Boss boss, int level) {
        return SectorFight(boss, level, 12736, roll);
    };
    for (int level = 0; level < 5; ++level) {
        auto g = fight(Boss::Glitch, level);
        const auto shoot = [&](int i) {
            const auto& d = g.enemies[i];
            Fire(g.shots, d.x, d.y, 0, -810);
            return Step(g, g.now + 8, g.ship, roll);
        };
        auto& z = g.glitch;
        for (int i = 1; i <= 2; ++i) {
            assert(z.hp[i - 1] == (level == 0 ? 8 : 9));
            for (int j = 1; j < z.hpMax; ++j) assert(!shoot(i).destroyed);
            assert(g.enemies[i].alive && z.stunned(g.now) == (i == 2));
            if (i == 2) Fire(g.hostile, g.ship, 120, 0, 100);
            assert(shoot(i).destroyed && !g.enemies[i].alive);
            assert(z.stunnedUntil == g.now + (i == 2 ? kGlitchTiming[level].coreStun : kGlitchTiming[level].wingStun));
            if (i == 1) {
                shoot(0); shoot(0);
                assert(g.hull == g.maxHull);
                shoot(0);
                assert(g.hull == g.maxHull - 1);
            }
        }
        assert(!g.hostile[0].on && !z.linked() && g.kills == kWaveSlots * 3 && !z.guard);
        assert(z.stunnedUntil == g.now + kGlitchTiming[level].coreStun && g.nextAttack == z.stunnedUntil + 360);
        const float x = g.enemies[0].x;
        shoot(0);
        assert(g.hull == g.maxHull - 2);
        Step(g, z.stunnedUntil - 1, x, roll);
        assert(g.enemies[0].x == x && g.attacker < 0);
        Step(g, g.nextAttack + 8, x, roll);
        assert(g.hostile[0].on && g.hostile[0].dy > g.skill.speed && g.nextAttack < g.now + g.skill.interval);
        Step(g, z.mergeAt + 16, x, roll);
        assert(!z.stunned(g.now) && !z.merged());

        g = fight(Boss::Raster, level);
        g.safeUntil = 120000;
        auto& r = g.raster;
        bool saw[kLaserModes]{}, warning = false;
        for (unsigned t = g.waveAt; t < g.waveAt + 38000; t += 16) {
            Step(g, t, g.ship, roll);
            assert(g.attacker < 0 && !g.hostile[0].on);
            if (!r.active) continue;
            assert(r.index >= 0 && r.index < kLaserModes);
            saw[static_cast<int>(r.mode())] = true;
            if (r.edges) {
                auto copy = r;
                assert(!Lasers(copy, t, level, false, kMargin, roll));
                warning = true;
            }
            if (r.wall > 0) {
                assert(warning && r.wall <= kColumn);
                assert(!r.ray || r.wall == kColumn);
            }
            const auto f = View(g, kWidth, kHeight, "WIN", "LOSE");
            assert(!f.boxes.back().on && !f.beams.back().on && !f.front.back().on);
            if (r.flash) {
                int gaps = 0;
                for (int lane = 0; lane < 7; ++lane) {
                    auto copy = r;
                    const bool hit = Lasers(copy, t, level, false, (lane + 0.5f) * kLane, roll);
                    assert(hit != r.gap(lane));
                    gaps += !hit;
                }
                assert(gaps == 2);
            }
            if (r.fired) {
                auto copy = r;
                assert(Lasers(copy, t, level, false, r.aim, roll));
                assert(!Lasers(copy, t, level, false, r.aim + 55, roll));
            }
            for (const auto& band : r.bands) if (std::fabs(band.y - kDeck) < 10) {
                auto copy = r;
                assert(!Lasers(copy, t, level, false, band.x, roll));
                assert(Lasers(copy, t, level, false, band.x + band.halfGap + 1, roll));
            }
        }
        for (bool used : saw) assert(used);
        assert(warning);
    }
}

inline void TestSectorEffects()
{
    using namespace sector;
    std::mt19937 gen(27);
    auto roll = [&](std::size_t n) { return gen() % n; };
    auto g = SectorFight(Boss::Raster, 4, 10000, roll);
    const auto frame = [&] { return View(g, kWidth, kHeight, "CLEAR", "LOST"); };
    g.raster.order[0] = Laser::Hunt;
    g.safeUntil = 60000;
    Step(g, g.raster.next, g.ship, roll);
    const auto& r = g.raster;
    const auto fire = r.start + r.period - kRayFlash;
    Step(g, fire - 1, g.ship, roll);
    assert(!r.tracking && !r.fired && r.radius == 43 && g.hull == 42);
    g.sparks = {};
    Step(g, fire, g.ship, roll);
    assert(r.fired && g.sparks.next == 9);
    for (const auto& spark : g.sparks.items) if (spark.life)
        assert(spark.speedY < 0 && std::string_view("01*/\\|").find(spark.glyph) != std::string_view::npos);
    const auto strike = frame();
    assert(std::any_of(strike.boxes.begin(), strike.boxes.end(), [&](const auto& b) {
        return b.on && b.rgb == kDanger && std::fabs(b.width - 2 * r.radius) < 0.1f;
    }));
    // Sparks, the bits streaming down the beam and the glyphs thrown off where it lands.
    const auto bits = [](const arcade::Glyph& item) {
        return item.on && item.text.size() == 1 && std::string_view("01*/\\|").find(item.text[0]) != std::string_view::npos;
    };
    assert(std::count_if(strike.back.begin(), strike.back.end(), bits) >= 9 + 6 + 3);
    Step(g, fire + 48, g.ship, roll);
    const auto rayWidth = [](const arcade::Frame& f) {
        for (const auto& beam : f.beams)
            if (beam.on && beam.rgb == kDanger && beam.length > 200) return beam.thick;
        return 0.f;
    };
    const auto later = frame();
    assert(r.fired && g.sparks.next == 9 && rayWidth(strike) > 0 && rayWidth(later) > 0);
    assert(rayWidth(strike) != rayWidth(later));
    g.winner = 1;
    g.overAt = g.now;
    assert(frame().labels[0].text == "CLEAR" && frame().front[0].text == "CONNECTING...");
    Step(g, g.overAt + 2900, g.ship, roll);
    assert(frame().front[0].text == "ACCESS GRANTED" && !frame().front[1].on);
}

inline float SectorPilot(const sector::Game& round, unsigned ms)
{
    using namespace sector;
    float aim = round.ship;
    float best = kWidth;
    for (int i = 0; i < (round.wave == 3 ? 1 : kWaveSlots); ++i) {
        const auto& d = round.enemies[i];
        const float distance = std::fabs(round.ship - d.x);
        if (!d.alive || d.destination >= 0 || distance >= best) continue;
        best = distance;
        auto predicted = round;
        Formation(predicted, ms + static_cast<unsigned>((kDeck - d.y) * 0.93f));
        aim = predicted.enemies[i].x;
    }
    if (round.wave == 3 && round.boss == Boss::Glitch && round.glitch.linked() && !round.glitch.merged()) {
        auto ahead = round;
        Formation(ahead, ms + 285);
        aim = ahead.enemies[round.glitch.hp[0] ? 1 : 2].x;
    }
    if (round.wave == 3 && round.boss == Boss::Arachnid) {
        // Prioritize shooting cocoons before they hatch!
        for (const auto& c : round.spider.cocoons) {
            if (c.alive) { aim = c.x; break; }
        }
    }
    if (round.mine.on && round.mine.burstAt && round.mine.burstAt < ms + 200 && std::fabs(aim - round.mine.x) < kBlast + 16)
        aim = round.mine.x + (round.mine.x > kWidth / 2 ? -80 : 80);
    if (round.raster.active) {
        const auto& r = round.raster;
        if (r.scissor) {
            if (r.mode() == Laser::Corridor) return (r.scissorA + r.scissorB) / 2;
            return round.ship < kWidth / 2 ? kMargin + kEdgeRoom / 2 : kWidth - kMargin - kEdgeRoom / 2;
        }
        if (r.mode() == Laser::Grid && !r.gap(static_cast<int>(std::clamp(aim, kMargin, kWidth - kMargin) / kLane))) {
            const float a = (r.offset + 0.5f) * kLane, b = ((r.offset + 3) % 7 + 0.5f) * kLane;
            aim = std::fabs(round.ship - a) < std::fabs(round.ship - b) ? a : b;
        }
        if (r.mode() == Laser::Sweep)
            for (const auto& band : r.bands) if (band.y > kDeck - 110 && band.y < kDeck + 20) { aim = band.x; break; }
        if (r.mode() == Laser::Hunt || r.mode() == Laser::Crush) {
            // Keep inside the closing walls first, then step out of the ray.
            if (r.edges || r.wall > 0) aim = std::clamp(aim, kColumn + 5, kWidth - kColumn - 5);
            if (std::fabs(aim - r.aim) < 72) aim = r.aim + (r.aim > kWidth / 2 ? -80 : 80);
        }
    }
    if (round.wave == 3 && round.boss == Boss::Sentry) {
        const auto& st = round.sentry;
        // During Mortar, prioritize intercepting a falling shell if not about to explode on us.
        if (st.active && st.move == SentryMove::Mortar) {
            for (const auto& sh : st.shells) {
                if (sh.alive && !sh.exploded && sh.y < kDeck - 110.f) { aim = sh.x; break; }
            }
        }
    }
    const auto fist = Punch(round, ms);
    const auto cl = CoilClap(round, ms);
    const auto hm = CoilHammer(round, ms);
    const auto swp = CoilHaymaker(round, ms);
    auto safe = [&](float x) {
        if (x < kMargin || x > kWidth - kMargin) return false;
        if (round.wave == 3 && round.boss == Boss::Sentry) {
            const auto& st = round.sentry;
            for (const auto& sh : st.shells) {
                if (!sh.alive) continue;
                if ((sh.exploded || sh.y > kDeck - 135.f) && std::fabs(x - sh.x) < kMortarRadius + 14.f)
                    return false;
            }
            if (st.active && st.move == SentryMove::Shield && (st.beamFired || ms + 320 >= st.beamFireAt)) {
                if (std::fabs(x - round.enemies[0].x) < st.shieldBeamRadius() + 16.f) return false;
            }
        }
        if (!round.fistSpent && (fist.aiming || fist.down)) {
            if (std::fabs(x - round.fistX) < kFistRadius + (fist.aiming ? 95.f : 18.f)) return false;
            if (fist.down && (round.ship - round.fistX) * (x - round.fistX) < 0) return false;
        }
        if (cl.active && (cl.warn || cl.hot)) {
            const float pad = 18.f;
            if (cl.inward) {
                if (std::fabs(x - cl.center) <= cl.halfSpan + pad) return false;
            } else {
                if (std::fabs(x - cl.center) >= cl.halfSpan - pad) return false;
            }
        }
        if (hm.active && (hm.aiming || hm.down)) {
            if (std::fabs(x - hm.leftX) < kFistRadius + 16.f || std::fabs(x - hm.rightX) < kFistRadius + 16.f)
                return false;
            if (hm.aiming && std::fabs(x - hm.corridorX) > hm.gapHalf - 8.f) return false;
        }
        if (swp.active && (swp.aiming || swp.sweeping)) {
            const float lo = (std::min)(swp.startX, swp.endX) - kFistRadius - 18.f;
            const float hi = (std::max)(swp.startX, swp.endX) + kFistRadius + 18.f;
            if (x >= lo && x <= hi) return false;
        }
        for (const auto& sw : round.shocks) {
            if (!sw.on) continue;
            const float rem = sw.endAt > ms ? static_cast<float>(sw.endAt - ms) * 0.001f : 0.f;
            const float endX = sw.x + sw.dx * rem;
            const float lo = (std::min)(sw.x, endX) - 24.f;
            const float hi = (std::max)(sw.x, endX) + 24.f;
            if (x >= lo && x <= hi) return false;
            if ((round.ship - sw.x) * (x - sw.x) < 0) return false;
        }
        for (const auto& b : round.beams) {
            if (!b.on) continue;
            if (b.fireAt < ms + 280 && std::fabs(x - b.toX) < b.radius + 18) return false;
            if (b.fired && (round.ship - b.toX) * (x - b.toX) < 0) return false;
        }
        if (round.wave == 3 && round.boss == Boss::Glitch) {
            const auto& s = round.glitch.sniper;
            const auto& b = round.glitch.bomb;
            if (s.fire && s.fire < ms + 280 && std::fabs(x - s.aim) < s.radius + 16) return false;
            if (s.fired && (round.ship - s.aim) * (x - s.aim) < 0) return false;
            if (b.impact && b.impact < ms + 360 && std::fabs(x - b.target) < b.radius + 16) return false;
        }
        if (round.wave == 3 && round.boss == Boss::Hive) {
            for (const auto& ho : round.hive.hornets)
                if (ho.alive && ho.diving && ho.y > kDeck - 180 && std::fabs(x - ho.targetX) < 38) return false;
            for (const auto& o : round.hive.orbiters)
                if (o.alive && o.diving && o.y > kDeck - 180 && std::fabs(x - o.x) < 38) return false;
        }
        if (round.wave == 3 && round.boss == Boss::Arachnid) {
            if (InWeb(round, ms, x)) return false;
            const float slamR = 36.f + 3.f * round.level + 16.f;
            for (const auto& sl : round.spider.slams)
                if (sl.on && sl.hitAt < ms + 260 && std::fabs(x - sl.x) < slamR) return false;
            for (const auto& sp : round.spider.spiderlings)
                if (sp.alive && sp.landed && std::fabs(x - sp.x) < kSpiderBlast + 18) return false;
        }
        for (const auto& shot : round.hostile) {
            if (!shot.on || shot.dy <= 1.f) continue;
            const float seconds = (kDeck - shot.y) / shot.dy;
            if (seconds < -0.05f || seconds > 0.36f) continue;
            float hitX = shot.x + seconds * shot.dx;
            // A bank shot that has not met its wall yet comes off it mirrored.
            if (shot.bouncer && hitX < kBounceWall) hitX = 2 * kBounceWall - hitX;
            if (shot.bouncer && hitX > kWidth - kBounceWall) hitX = 2 * (kWidth - kBounceWall) - hitX;
            const float pad = (shot.swirl || shot.homing) ? 48.f : 34.f;
            if (std::fabs(x - hitX) < pad) return false;
            if (seconds < 0.14f && (round.ship - hitX) * (x - hitX) < 0) return false;
        }
        return true;
    };
    for (float offset = 0; offset < kWidth; offset += 8) {
        if (safe(aim + offset)) return aim + offset;
        if (safe(aim - offset)) return aim - offset;
    }
    return aim;
}

// This pilot only revises its aim every 220 +/- 32 ms, with a 14-unit standard
// deviation. Keep its RNG separate from effects and from the perfect pilot tests.
inline int GlitchPilotWins(int level, int trials)
{
    using namespace sector;
    int wins = 0;
    for (int seed = 0; seed < trials; ++seed) {
        std::mt19937 rng(seed), pilot(seed);
        auto roll = [&](std::size_t n) { return rng() % n; };
        auto g = Start(0, level, Boss::Glitch, roll, true);
        float aim = g.ship;
        unsigned next = 0;
        for (unsigned ms = 16; ms < 60000 && !g.winner; ms += 16) {
            if (ms >= next) {
                next = ms + 188 + pilot() % 65;
                aim = SectorPilot(g, ms) + std::normal_distribution<float>(0, 14)(pilot);
            }
            Step(g, ms, aim, roll);
        }
        assert(g.winner);
        wins += g.winner == 1;
    }
    return wins;
}

inline void TestGlitchBalance()
{
    constexpr int trials = 5000;
    constexpr const char* names[] = {"Very Easy", "Easy", "Average", "Hard", "Very Hard"};
    for (int level = 0; level < 5; ++level) {
        const int wins = GlitchPilotWins(level, trials);
        const int target = 90 - 10 * level;
        std::printf("GLITCH %s, boss only: %d/%d pilot wins (%.1f%%)\n",
                    names[level], wins, trials, 100.0 * wins / trials);
        assert(std::abs(wins * 100 - target * trials) <= 5 * trials);
    }
}

inline void TestSectorMouse()
{
    using namespace sector;
    std::mt19937 rng(432);
    auto roll = [&](std::size_t n) { return rng() % n; };
    auto g = Start(0, 3, Boss::Sentry, roll);
    const auto move = [&](unsigned dt, float dx) {
        return StepMouse(g, g.now + dt, dx, roll);
    };
    // Fixed balance speed cap: 2100 u/s -> at most 33.6 units in 16 ms.
    move(16, 900);
    assert(std::fabs(g.ship - (kWidth / 2 + kShipSpeed * .016f)) < .01f);
    assert(g.mouseLead > 100.f);
    // Instant reversal: pulling back cancels leftover rightward lead on the very same frame.
    const float peak = g.ship;
    move(16, -12);
    assert(g.ship < peak && g.mouseLead <= 0);
    // Monotonic settle with zero overshoot.
    g = Start(0, 3, Boss::Sentry, roll);
    move(16, 60);
    for (int i = 0; i < 16; ++i) {
        move(16, 0);
        assert(g.ship <= kWidth / 2 + 60.01f);
    }
    assert(std::fabs(g.ship - (kWidth / 2 + 60.f)) < .5f);
    // Micro-jitter at rest is damped instead of snapping 1:1 like a raw cursor.
    g = Start(0, 3, Boss::Sentry, roll);
    for (int i = 0; i < 10; ++i) {
        const float a = g.ship;
        move(16, 1.4f);
        assert(g.ship - a > 0 && g.ship - a < .6f);
        const float b = g.ship;
        move(16, -1.4f);
        assert(b - g.ship > 0 && b - g.ship < .6f);
    }
    // Zero-dt or non-finite inputs do not move the ship; gamepad Step clears mouseLead.
    const float hold = g.ship;
    move(0, 100);
    assert(g.ship == hold);
    Step(g, g.now + 8, g.ship, roll);
    assert(g.mouseLead == 0);
    // Wall clamp never accumulates off-screen debt; first opposite move leaves the wall.
    for (int i = 0; i < 40; ++i) move(16, 200);
    assert(g.ship == kWidth - kMargin && g.mouseLead == 0);
    move(16, -10);
    assert(g.ship < kWidth - kMargin);
    for (int i = 0; i < 60; ++i) move(16, -200);
    assert(g.ship == kMargin && g.mouseLead == 0);
    move(16, 10);
    assert(g.ship > kMargin);
    // Arachnid web slows top speed to 0.38x.
    g = SectorFight(Boss::Arachnid, 3, 12000, roll);
    g.spider.webs[0] = {true, 460, 100, 20000};
    move(16, 200);
    assert(std::fabs(g.ship - (460.f + kShipSpeed * .38f * .016f)) < .02f);
}

inline void TestSectorPassages()
{
    using namespace sector;
    std::mt19937 rng(628);
    auto roll = [&](std::size_t n) { return rng() % n; };
    for (int level = 0; level < 5; ++level) for (bool angry : {false, true}) {
        for (auto mode : {Laser::Scissor, Laser::Corridor}) for (int dir : {-1, 1}) {
            Raster r{};
            r.order[0] = mode;
            StartLaser(r, 100, level, angry, roll);
            r.direction = dir;
            bool crossed = false, narrowing = false, opening = false;
            float prev = 0;
            for (unsigned t = 0; t < r.duration; t += 4) {
                const unsigned now = r.start + t;
                Lasers(r, now, level, angry, kWidth / 2, roll);
                assert(r.scissor && r.scissorHot == (t >= kScissorWarn));
                assert(Lasers(r, now, level, angry, r.scissorA, roll) == r.scissorHot);
                if (mode == Laser::Scissor) {
                    crossed |= r.scissorA > r.scissorB;
                    for (float edge : {kMargin + kEdgeRoom - 1, kWidth - kMargin - kEdgeRoom + 1})
                        assert(!Lasers(r, now, level, angry, edge, roll));
                } else {
                    const float left = r.scissorA + r.scissorRadius, right = r.scissorB - r.scissorRadius;
                    assert(left >= kMargin && right <= kWidth - kMargin && right - left >= 155.99f);
                    for (float x : {left + 1, (left + right) / 2, right - 1})
                        assert(!Lasers(r, now, level, angry, x, roll));
                    if (t > kScissorWarn) {
                        narrowing |= right - left < prev;
                        opening |= right - left > prev;
                    }
                    prev = right - left;
                }
            }
            assert(mode == Laser::Scissor ? crossed : narrowing && opening);
            if (mode == Laser::Corridor) {
                // Even at the 50 ms frame cap, steering to the last visible
                // centre must be sufficient, with no lookahead into the next frame.
                auto g = SectorFight(Boss::Raster, level, 10000, roll);
                if (angry) g.hull = g.maxHull / 2;
                auto& live = g.raster;
                live.order[0] = mode;
                g.ship = dir > 0 ? kMargin : kWidth - kMargin;
                StepMouse(g, live.next, 0, roll);
                live.direction = dir;
                while (live.active) {
                    const float centre = (live.scissorA + live.scissorB) / 2;
                    const auto event = StepMouse(g, g.now + 50, centre - (g.ship + g.mouseLead), roll);
                    assert(!event.hit);
                }
            }
        }
        // A ship following either marked edge of either opening must survive
        // the complete barrage, including its tail after the next special starts.
        // Crossing both webs to the far opening can take ~740 ms at 2100.
        constexpr unsigned crossingMs = 820u;
        for (float start : {kMargin, kWidth / 2, kWidth - kMargin})
        for (float side : {-1.f, 1.f}) for (float edge : {-1.f, 1.f}) {
            auto g = SectorFight(Boss::Arachnid, level, 10000, roll);
            if (angry) g.hull = g.maxHull / 2;
            g.ship = start;
            Step(g, g.nextSpecial, start, roll);
            const auto& sp = g.spider;
            assert(sp.webStart && g.attacker < 0);
            while (g.now < sp.clearAt) {
                const float gap = WebGap(sp, static_cast<float>(g.now + 8 - sp.webStart));
                const float x = (side < 0 ? gap : kWidth - gap) + edge * WebHalfGap(level);
                const float nextGap = WebGap(sp, static_cast<float>(g.now + 16 - sp.webStart));
                const float vel = ((side < 0 ? nextGap : kWidth - nextGap) - (side < 0 ? gap : kWidth - gap)) / .008f;
                const float aim = x + vel / kMinMouseRate;
                const auto event = StepMouse(g, g.now + 8, aim - (g.ship + g.mouseLead), roll);
                assert(!event.hit && !g.salvo && (g.now >= sp.clearAt || g.attacker < 0));
                if (g.now > sp.webStart + crossingMs) assert(std::fabs(g.ship - x) < 2);
            }
            assert(sp.barrageStep > 0 && g.shields == kShields);
            Step(g, g.now + 480, g.ship, roll);
            assert(g.salvo > 0);
        }
    }
}

inline void TestSectorZero()
{
    TestSectorMouse();
    TestSectorPassages();
    using namespace sector;
    TestSectorAttacks();
    TestSectorBossStart();
    TestSectorWaves();
    TestGlitchWings();
    TestGlitchRhythm();
    TestGlitchBalance();
    TestSectorNewBosses();
    TestSectorEffects();
    std::mt19937 rng(1729);
    auto random = [&](std::size_t n) { return std::uniform_int_distribution<std::size_t>(0, n - 1)(rng); };
    // Simultaneous impacts spend one shield. A repair restores it and rapid fire expires.
    auto g = Start(0, 2, Boss::Sentry, random);
    for (int i = 0; i < 2; ++i) Fire(g.hostile, g.ship, kDeck, 0, 0);
    assert(Step(g, 8, g.ship, random).hit && g.shields == 2);
    g.drop = {true, true, g.ship, kDeck};
    assert(Step(g, 16, g.ship, random).pickup && g.shields == 3);
    g.drop = {true, false, g.ship, kDeck};
    assert(Step(g, 24, g.ship, random).pickup && g.boostUntil == 3824);

    for (int level = 0; level < 5; ++level) {
        if (level) assert(kSkills[level].hull > kSkills[level - 1].hull);
        // A stationary target loses. A pilot with threat prediction can win every boss.
        for (Boss boss : {Boss::Sentry, Boss::Hive, Boss::Coil, Boss::Raster, Boss::Glitch, Boss::Arachnid})
        for (bool pilot : {false, true}) {
            rng.seed(1729 + level * kBossCount + static_cast<int>(boss));
            const unsigned start = 0xFFFFF000u; // also exercise the unsigned clock wrap
            auto round = Start(start, level, boss, random);
            int arrivals = 0, endings = 0;
            for (unsigned ms = 16; ms < 90000 && !Finished(round); ms += 16) {
                const float aim = pilot && !round.winner ? SectorPilot(round, ms) : kWidth / 2;
                const auto e = Step(round, start + ms, aim, random);
                arrivals += e.boss;
                endings += e.over;
                assert(round.ship >= kMargin && round.ship <= kWidth - kMargin);
                assert(round.shields >= 0 && round.shields <= kShields);
                const auto frame = View(round, kWidth, kHeight, "WIN", "LOSE");
                if (round.winner) assert(frame.labels[0].text == (pilot ? "WIN" : "LOSE"));
                assert(!frame.boxes.back().on && !frame.beams.back().on && !frame.back.back().on);
                for (const auto& b : frame.boxes) {
                    if (b.on) assert(b.width > 0 && b.height > 0 && std::isfinite(b.x) && std::isfinite(b.y));
                }
            }
            assert(Finished(round) && endings == 1);
            assert(round.winner == (pilot ? 1 : 2));
            if (pilot) {
                assert(arrivals == 1 && round.hull == 0);
                assert(round.kills == kWaveSlots * 3 && round.overAt - start > round.waveAt);
            }
        }
    }
}
