#pragma once

#include "Pong.h"
#include "Decrypt.h"
#include "SectorTests.h"

inline void TestArcadeFeedback()
{
    namespace sound = arcade::sfx;
    // Capture the same calls the runtime forwards to PlayFormSound.
    const auto listen = [](arcade::Feedback& fx, unsigned now, float gain = 1.f) {
        std::array<unsigned, 2> ids{};
        std::size_t count = 0;
        fx.Flush(now, gain, [&](unsigned id, float volume) {
            assert(count < ids.size() && id && volume > 0 && volume <= gain);
            ids[count++] = id;
        });
        return ids;
    };
    arcade::Feedback fx;
    fx.Sound(sound::shot);
    assert(!listen(fx, 0, 0)[0] && !listen(fx, 0)[0]);
    fx.Sound(sound::shot);
    assert(listen(fx, ~10u, .5f)[0] == sound::shot.form);
    fx.Sound(sound::shot);
    assert(!listen(fx, 7)[0]); // wraparound
    fx.Sound(sound::shot);
    fx.Sound(sound::lock);
    fx.Sound(sound::shieldHit);
    const auto pair = listen(fx, 400);
    assert(pair[0] == sound::shieldHit.form && pair[1] == sound::lock.form);
    fx.Sound(sound::powerDown);
    fx.Sound(sound::blast);
    const auto last = listen(fx, 401);
    assert(last[0] == sound::powerDown.form && !last[1]);
    fx.shake.Kick(20, 6, -8, 300);
    fx.shake.Kick(21, 1, 1, 100);
    assert(fx.shake.at == 20 && fx.shake.Envelope(320) == 0);

    std::mt19937 generator(31);
    auto roll = [&](std::size_t n) { return generator() % n; };
    {
        const auto court = pong::CourtOf(665, 476);
        auto g = pong::Start(0, court, pong::SkillFor(2), 1);
        pong::Step(g, g.serveAt, g.you, roll);
        assert(listen(g.feedback, g.now)[0] == sound::serve.form);
        for (const bool player : {true, false}) {
            g.ballX = player ? court.YouFace() + 1 : court.CpuFace() - 1;
            g.ballY = player ? g.you : g.cpu;
            g.speedX = player ? -900.f : 900.f;
            g.speedY = 0;
            assert(pong::Step(g, g.now + 48, g.you, roll) == pong::Event::Hit);
            assert(listen(g.feedback, g.now)[0] == (player ? sound::paddle : sound::opponent).form);
            const auto v = pong::View(g, "W", "L", roll);
            assert((player ? v.shakeX < 0 : v.shakeX > 0) && v.shakeY == 0);
        }
        g.ballX = -court.ball;
        assert(pong::Step(g, g.now + 16, g.you, roll) == pong::Event::Over);
        assert(listen(g.feedback, g.now)[0] == sound::lost.form);
    }
    {
        const auto court = decrypt::CourtOf(665, 476, 17, 17.5f);
        auto fresh = [&]() {
            auto g = decrypt::Start(5000, court, decrypt::SkillFor(4));
            g.nextSpawn = g.nextSpecial = 60000;
            return g;
        };
        for (unsigned step : {8u, 16u, 33u, 50u}) {
            auto g = fresh();
            decrypt::SpawnBomb(g, roll);
            const unsigned end = g.bombs[0].blowAt;
            int ticks = 0, blasts = 0;
            for (unsigned t = g.now; t <= end + 60; t += step) {
                decrypt::Step(g, t, g.coreX, g.coreY, roll);
                const auto id = listen(g.feedback, t)[0];
                ticks += id == sound::tick.form;
                blasts += id == sound::blast.form;
            }
            assert(ticks == 6 && blasts == 1 && g.feedback.shake.duration);
        }
        auto g = fresh();
        g.safeUntil = 60000;
        decrypt::SpawnHex(g, roll);
        assert(listen(g.feedback, g.now)[0] == sound::lock.form);
        const auto fire = g.hexes[0].fireAt;
        decrypt::Step(g, fire, g.coreX, g.coreY, roll);
        const auto volley = listen(g.feedback, fire);
        assert(volley[0] == sound::beam.form && !volley[1] && g.feedback.shake.at == fire);
        decrypt::Step(g, fire + 16, g.coreX, g.coreY, roll);
        assert(!listen(g.feedback, g.now)[0]);
        g = fresh();
        g.shields = 1;
        g.packets[0] = {true, decrypt::Kind::Block, g.coreX, g.coreY, 8, 8};
        decrypt::Step(g, g.now + 16, g.coreX, g.coreY, roll);
        assert(g.winner == 2 && listen(g.feedback, g.now)[0] == sound::powerDown.form);
        assert(decrypt::View(g, "%d", "W", "L", roll).shakeY != 0);
    }
    {
        using namespace sector;
        auto g = SectorFight(Boss::Coil, 2, 10000, roll);
        g.nextAttack = 60000;
        Step(g, g.nextSpecial + 8, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::charge.form);
        const unsigned strike = g.specialAt + FistWindup(g.level) + kFistDrop;
        Step(g, strike - 1, kMargin, roll);
        assert(listen(g.feedback, g.now)[0] == sound::swing.form);
        assert(!Step(g, strike, kMargin, roll).hit);
        assert(listen(g.feedback, g.now)[0] == sound::slam.form);
        assert(View(g, 665, 476, "W", "L").shakeY == 6);
        Step(g, strike + 16, kMargin, roll);
        assert(!listen(g.feedback, g.now)[0] && g.feedback.shake.at == strike);

        g = SectorFight(Boss::Sentry, 2, 10000, roll);
        g.sentry.cycle = 3; // Next special is Stagger Shield
        g.nextSpecial = g.now - g.start;
        Step(g, g.now + 8, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::charge.form);
        Fire(g.shots, g.enemies[0].x, g.enemies[0].y + 42.f, 0, -1080);
        Step(g, g.now + 8, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::blocked.form);
        while (g.sentry.shieldHp > 1) {
            Fire(g.shots, g.enemies[0].x, g.enemies[0].y + 42.f, 0, -1080);
            Step(g, g.now + 8, g.ship, roll);
        }
        Fire(g.shots, g.enemies[0].x, g.enemies[0].y + 42.f, 0, -1080);
        Step(g, g.now + 8, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::blast.form && g.sentry.stunned(g.now - g.start));

        g = SectorFight(Boss::Hive, 2, 10000, roll);
        g.nextAttack = 60000;
        Step(g, g.nextSpecial, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::launch.form);
        Step(g, g.specialAt + kWallAim, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::lock.form);

        g = SectorFight(Boss::Raster, 2, 10000, roll);
        g.safeUntil = 60000;
        g.raster.order[0] = Laser::Grid;
        Step(g, g.raster.next, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::scan.form);
        Step(g, g.raster.start + g.raster.period - kGridFlash, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::beam.form && g.feedback.shake.at == g.now);
        Step(g, g.now + 40, g.ship, roll);
        assert(!g.feedback.pending[sound::Hazard].form && !listen(g.feedback, g.now)[0]);

        g = SectorFight(Boss::Glitch, 2, 10000, roll);
        const auto intro = listen(g.feedback, g.now);
        assert(intro[0] == sound::boss.form && intro[1] == sound::glitch.form);
        Events e;
        for (int wing : {1, 2}) while (g.glitch.hp[wing - 1]) HitGlitch(g, wing, g.now, e);
        const auto error = listen(g.feedback, g.now);
        assert(error[0] == sound::error.form && !error[1]);
        g.nextShot = g.now + 8;
        Step(g, g.glitch.stunnedUntil - 1, g.ship, roll);
        assert(!listen(g.feedback, g.now)[0]);
        Step(g, g.now + 1, g.ship, roll);
        assert(listen(g.feedback, g.now)[0] == sound::rage.form);
        Step(g, g.now + 8, g.ship, roll);
        assert(!listen(g.feedback, g.now)[0]);

        for (bool win : {true, false}) {
            g = SectorFight(Boss::Sentry, 2, 10000, roll);
            g.shields = g.hull = 1;
            if (win) Fire(g.shots, g.enemies[0].x, g.enemies[0].y, 0, 0);
            else Fire(g.hostile, g.ship, kDeck, 0, 0);
            assert(Step(g, g.now + 8, g.ship, roll).over);
            assert(listen(g.feedback, g.now)[0] == (win ? sound::meltdown : sound::powerDown).form);
            assert(View(g, 665, 476, "W", "L").shakeX == 6);
            Step(g, g.now + 400, g.ship, roll);
            assert(View(g, 665, 476, "W", "L").shakeX == 0 && !listen(g.feedback, g.now)[0]);
        }
    }
}
