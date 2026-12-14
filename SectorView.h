#pragma once
#include "SectorSpiderArt.h"

namespace sector {

inline const char* BossName(Boss boss)
{
    constexpr const char* names[kBossCount] = {"SENTRY", "HIVE", "COIL", "RASTER", "GLITCH", "ARACHNID"};
    return names[static_cast<int>(boss)];
}

// The 16 stars and at most 22 sparks stay behind every collision shape.
inline arcade::Frame View(const Game& g, float width, float height,
                          const std::string& winText, const std::string& loseText,
                          const std::string& pauseHint = "[P] PAUSE")
{
    arcade::Frame frame{};
    g.feedback.shake.Draw(frame, g.now, width, height);
    arcade::Painter p{frame};
    const unsigned elapsed = g.now - g.start;
    const float t = static_cast<float>(elapsed) * 0.001f;
    const bool boss = g.wave == 3;
    const float sx = width / kWidth, sy = height / kHeight;
    constexpr float S = kScale;
    const arcade::gfx::Canvas canvas{p,sx,sy};
    float depth = z::hud;
    const auto layer = [&](float d) { depth = d; };
    const auto box = [&](float x, float y, float w, float h, float light = 0, float alpha = 1, unsigned rgb = 0) {
        canvas.At(depth).Rect({x,y},w,h,{rgb,alpha,light});
    };
    const auto line = [&](float x, float y, float u, float v, float thick, float light, float alpha = 1, unsigned rgb = 0) {
        canvas.At(depth-z::under).Line({x,y},{u,v},thick,{rgb,alpha,light});
    };
    const auto text = [&](float x, float y, const std::string& value, float light = 0) {
        p.AddFront({true, x * sx, y * sy, 1, light, value});
    };
    const int stars = !boss || g.winner ? 16 : (g.boss == Boss::Raster || g.boss == Boss::Coil || g.boss == Boss::Sentry || g.boss == Boss::Hive || g.boss == Boss::Arachnid) ? 4 : g.boss == Boss::Glitch ? 0 : 12;
    for (int i = 0; i < stars; ++i) {
        const float y = 56 + std::fmod(112.f * i + t * (36.f + 20.f * (i % 3)), 536.f);
        p.AddBack({true, (22.f + (i * 193) % 876) * sx, y * sy, 0.35f, 0, i % 4 ? "." : ":"});
    }
    const auto firstSpark = p.back;
    arcade::DrawSparks(g.sparks, g.now, p);
    for (auto i = firstSpark; i < p.back; ++i) {
        frame.back[i].x *= sx;
        frame.back[i].y *= sy;
    }
    if (g.winner == 1) {
        arcade::DrawConnectTransition(p, width, height, g.now - g.overAt, winText);
        return frame;
    }
    // HUD: no fail timer — show clean elapsed time.
    text(104, 19, boss ? BossName(g.boss) : "WAVE 0" + std::to_string(g.wave + 1));
    const unsigned secs = elapsed / 1000;
    const unsigned mins = secs / 60;
    const unsigned rem = secs % 60;
    const std::string clockStr = (mins < 10 ? "0" : "") + std::to_string(mins) + ":" +
                                 (rem < 10 ? "0" : "") + std::to_string(rem);
    p.AddFront({true, 460 * sx, 19 * sy, 0.85f, 0, clockStr, 0u});
    if (!pauseHint.empty()) {
        p.AddFront({true, 742 * sx, 19 * sy, 0.65f, 0.f, pauseHint, 0u, 3, {140 * sx, 25 * sy}});
    }
    for (int i = 0; i < 3; ++i) box(834.f + 30 * i, 19, 22, 12, 0.3f, i < g.shields ? 1.f : 0.15f);
    box(kWidth / 2, kHudY, kWidth, 2, 0, 0.3f);
    if (boss && g.hull > 0) {
        const float remaining = kWidth * g.hull / g.maxHull;
        layer(z::hudFill);
        box(remaining / 2, kHudY, remaining, 4, 0.55f);
    }
    if (g.winner) {
        const float pulse = arcade::Fade(g.now - g.overAt, 280);
        layer(z::veil);
        box(kWidth / 2, kHeight / 2, kWidth, kHeight, 1, 0.38f * pulse);
        p.AddLabel({true, width / 2, height / 2, 1, loseText});
        return frame;
    }

    const auto guide = [&](float x, float y, float target, float alpha) {
        const float was = depth;
        layer(z::zone);
        const float edge = std::clamp(target, 0.f, kWidth);
        const float endY = edge == target ? kDeck : y + (kDeck - y) * (edge - x) / (target - x);
        line(x, y, edge, endY, 1.7f, 0, alpha);
        if (edge == target) box(edge, kDeck + 22, 24, 3.5f, 1, alpha);
        layer(was);
    };

    if (boss) {
        if (g.boss == Boss::Sentry) {
            art::DrawSentry(canvas, g, elapsed, text);
        } else if (g.boss == Boss::Hive) {
            art::DrawHive(canvas, g, elapsed, text);
            art::HiveAdds(canvas, g, elapsed);
        } else if (g.boss == Boss::Raster) {
            art::DrawRaster(canvas, g, elapsed, text);
        } else if (g.boss == Boss::Glitch) {
            art::DrawGlitch(canvas, g, elapsed, text);
        } else if (g.boss == Boss::Arachnid) {
            art::DrawSpider(canvas, g, elapsed, text);
        } else {
            art::DrawCoil(canvas, g, elapsed, text);
        }
    } else {
        for (const auto& d : g.enemies) {
            if (!d.alive) continue;
            layer(z::adds);
            const float lift = std::sin(t * 9 + d.x * 0.02f) * 6 * S;
            const bool elite = IsElite(d.kind);
            if (elite) {
                // Elite HP bar
                if (d.maxHp > 1) {
                    const float bw = 48 * S;
                    box(d.x, d.y - 32 * S, bw, 3.5f * S, 0, 0.25f);
                    layer(z::addsCore);
                    box(d.x - bw * 0.5f + (bw * d.hp / d.maxHp) * 0.5f, d.y - 32 * S,
                        bw * d.hp / d.maxHp, 3.5f * S, 0.5f, 1, kGold);
                    layer(z::adds);
                }
                if (d.aiming) {
                    const float a = (elapsed - d.warningAt) % 140 < 70 ? 0.65f : 0.2f;
                    guide(d.x, d.y + 24, d.lock, a);
                    if (d.dualAim) guide(d.x, d.y + 24, d.lock2, a);
                }
                if (d.kind == Kind::Vortex) {
                    // Large diamond gyro + orbiting projectiles
                    for (float sign : {-1.f, 1.f}) {
                        line(d.x, d.y + sign * 26 * S, d.x + 32 * S, d.y, 5 * S, 0.4f, 1, kGold);
                        line(d.x, d.y + sign * 26 * S, d.x - 32 * S, d.y, 5 * S, 0.4f, 1, kGold);
                    }
                    box(d.x, d.y, 26 * S, 16 * S, 0.3f, 0.6f, kGold);
                    layer(z::addsCore);
                    const int orbs = 3 + (g.level >= 3 ? 1 : 0);
                    for (int k = 0; k < orbs; ++k) {
                        const float ph = d.orbitAngle + k * (6.283185f / orbs);
                        box(d.x + 34 * S * std::cos(ph), d.y + 20 * S * std::sin(ph), 9 * S, 9 * S, 0.5f, 1, kDanger);
                    }
                } else if (d.kind == Kind::Pincer) {
                    // Heavy wide caliper ship with dual laser prongs
                    box(d.x, d.y - 6 * S, 56 * S, 14 * S, 0.2f, 0.85f, kDanger);
                    layer(z::addsCore);
                    for (float sign : {-1.f, 1.f}) {
                        box(d.x + sign * 26 * S, d.y + 8 * S, 9 * S, 34 * S, 0.2f, 1, kDanger);
                        line(d.x + sign * 26 * S, d.y + 22 * S, d.x + sign * 16 * S, d.y + 28 * S, 4 * S, 0.6f, 1, kGold);
                    }
                    box(d.x, d.y + 4 * S, 18 * S, 10 * S, 0.7f, 1, kGold);
                } else if (d.kind == Kind::Seeker) {
                    // Large optic hunter pod
                    box(d.x, d.y, 50 * S, 28 * S, 0.15f, 0.45f, kMirror);
                    layer(z::addsCore);
                    for (float sign : {-1.f, 1.f}) {
                        line(d.x + sign * 28 * S, d.y - 16 * S, d.x + sign * 36 * S, d.y + 16 * S, 5 * S, 0.4f, 1, kMirror);
                        box(d.x + sign * 16 * S, d.y, 8 * S, 18 * S, 0.3f, 1, kGold);
                    }
                    box(d.x, d.y, 14 * S, 14 * S, 0.7f, 1, kDanger);
                } else {
                    // Aegis armored cruiser + front cyan barrier
                    box(d.x, d.y - 4 * S, 64 * S, 24 * S, 0.2f, 0.75f);
                    layer(z::addsCore);
                    for (float sign : {-1.f, 1.f})
                        box(d.x + sign * 30 * S, d.y + 4 * S, 10 * S, 26 * S, 0.3f, 1, kMirror);
                    if (d.shield > 0) {
                        box(d.x, d.y + 22 * S, 68 * S, 6 * S, 0.5f, 0.95f, kMirror);
                    }
                }
                layer(z::addsTop);
                box(d.x, d.y, 12 * S, 8 * S, 0.9f);
                continue;
            }
            if (d.kind == Kind::Scout) {
                box(d.x, d.y, 26 * S, 14 * S, 0, 0.55f);
                box(d.x, d.y - 10 * S, 12 * S, 4 * S);
                for (float sign : {-1.f, 1.f})
                    line(d.x + sign * 12 * S, d.y, d.x + sign * 22 * S, d.y + lift, 5 * S, 0.3f);
            } else if (d.kind == Kind::Diver) {
                for (float sign : {-1.f, 1.f}) {
                    line(d.x, d.y + 13 * S, d.x + sign * 21 * S, d.y - 11 * S, 5 * S, 0.4f);
                    box(d.x + sign * 10 * S, d.y - 7 * S, 5 * S, 16 * S + lift, 0, 1, kDanger);
                }
            } else if (d.kind == Kind::Predictor) {
                for (float sign : {-1.f, 1.f}) {
                    line(d.x + sign * 23 * S, d.y - 10 * S, d.x + sign * 9 * S, d.y + 4 * S, 5 * S, 0.5f);
                    box(d.x + sign * 14 * S, d.y + 6 * S, 4 * S, 17 * S, 0, 1, kMirror);
                }
                box(d.x, d.y - 7 * S, 18 * S, 5 * S, 0, 1, kMirror);
            } else if (d.kind == Kind::Miner) {
                box(d.x, d.y - 8 * S, 40 * S, 9 * S, 0, 0.85f);
                layer(z::addsCore);
                for (float sign : {-1.f, 1.f}) box(d.x + sign * 17 * S, d.y + 3 * S, 7 * S, 16 * S);
                box(d.x, d.y + 9 * S, 11 * S, 10 * S, 0, 1, kDanger);
            } else if (d.kind == Kind::Phaser) {
                const bool fade = d.destination >= 0;
                for (float sign : {-1.f, 1.f}) {
                    line(d.x, d.y + sign * 16 * S, d.x + 19 * S, d.y, 4 * S, 0, fade ? 0.2f : 1.f);
                    line(d.x, d.y + sign * 16 * S, d.x - 19 * S, d.y, 4 * S, 0, fade ? 0.2f : 1.f);
                    box(d.x + lift * sign, d.y + sign * 6 * S, 26 * S, 3 * S, 0, fade ? 0.2f : 1.f, kMirror);
                    if (fade) box(d.echoX + sign * 16 * S, d.echoY, 4 * S, 17 * S + lift, 0, 0.76f, kMirror);
                }
                if (fade) continue;
            } else if (d.kind == Kind::Bouncer) {
                // Chevron ricochet drone
                for (float sign : {-1.f, 1.f}) {
                    line(d.x, d.y - 12 * S, d.x + sign * 20 * S, d.y + 6 * S, 4.5f * S, 0.4f, 1, kGold);
                    line(d.x + sign * 20 * S, d.y + 6 * S, d.x + sign * 8 * S, d.y + 14 * S, 4 * S, 0.3f, 1, kMirror);
                }
            } else if (d.kind == Kind::Splitter) {
                // Prism triangle drone
                line(d.x, d.y - 15 * S, d.x - 18 * S, d.y + 11 * S, 4 * S, 0.4f, 1, kMirror);
                line(d.x, d.y - 15 * S, d.x + 18 * S, d.y + 11 * S, 4 * S, 0.4f, 1, kMirror);
                line(d.x - 18 * S, d.y + 11 * S, d.x + 18 * S, d.y + 11 * S, 4 * S, 0.4f, 1, kGold);
            } else if (d.kind == Kind::Railer) {
                // Sleek sniper barrel drone
                box(d.x, d.y - 4 * S, 30 * S, 8 * S, 0.2f, 0.85f, kDanger);
                box(d.x, d.y + 10 * S, 6 * S, 20 * S, 0.5f, 1, kDanger);
            } else {
                // Fork
                box(d.x, d.y - 5 * S, 34 * S, 6 * S, 0, 1, kGold);
                for (float sign : {-1.f, 1.f}) {
                    box(d.x + sign * 16 * S, d.y, 6 * S, 24 * S, 0, 1, kGold);
                    line(d.x + sign * 16 * S, d.y + 8 * S, d.x + sign * 22 * S, d.y + 14 * S, 4 * S, 0.4f);
                }
            }
            layer(z::addsTop);
            box(d.x, d.y, 10 * S, 6 * S, 0.85f);
        }
    }

    // BeamStrikes (Railer, Pincer, Sentry Prism Cross)
    art::BeamStrikes(canvas, g, elapsed);

    const auto& m = g.mine;
    if (m.on) {
        const bool boom = m.burstAt && elapsed >= m.burstAt;
        const float a = boom || elapsed % 180 < 90 ? 1.f : 0.42f;
        layer(z::zone);
        box(m.x, kDeck + 22, kBlast * 2, 4.5f, 0, a, kDanger);
        layer(z::halo);
        if (boom) box(m.x, kDeck - 25, kBlast * 2, 92, 0, 0.7f, kDanger);
        else {
            layer(z::shots);
            box(m.x, m.y, 18 * S, 18 * S, 0, a, kDanger);
            for (float s : {-1.f, 1.f}) line(m.x - 14 * S, m.y + s * 14 * S, m.x + 14 * S, m.y - s * 14 * S, 4 * S, 0.65f);
            if (m.burstAt) text(m.x, m.y - 30, "!", 1);
        }
    }
    if (g.attacker >= 0 && !(boss && g.boss == Boss::Glitch)) {
        const auto& d = g.enemies[g.attacker];
        const float y = d.y + (boss ? 36 : 13);
        const float alpha = (elapsed - g.warningAt) % 140 < 70 ? 0.7f : 0.22f;
        if (!boss && d.kind == Kind::Bouncer) {
            // The guide shows the bank shot: to the wall, then off it onto the marked spot.
            const auto bank = BankShot(d.x, y, g.lock);
            layer(z::zone);
            line(d.x, y, bank.wallX, bank.wallY, 1.7f, 0, alpha);
            line(bank.wallX, bank.wallY, g.lock, kDeck, 1.7f, 0, alpha);
            box(bank.wallX, bank.wallY, 5, 22, 1, alpha, kGold);
            box(g.lock, kDeck + 22, 24, 3.5f, 1, alpha);
        } else {
            Targets(g, [&](float target) { guide(d.x, y, target, alpha); });
        }
        layer(z::shots);
        box(d.x, y, 12 * S, 6 * S, 1, alpha);
    }
    layer(z::shots);
    for (const auto& s : g.shots) if (s.on) box(s.x, s.y, 4.5f, 14.5f, 0.74f);
    const bool stings = boss && g.boss == Boss::Hive, pixels = boss && g.boss == Boss::Glitch;
    const bool darts = boss && g.boss == Boss::Arachnid;
    for (std::size_t i = 0; i < g.hostile.size(); ++i) {
        const auto& s = g.hostile[i];
        if (!s.on) continue;
        if (s.reflected) box(s.x, s.y, 8, 16.5f, 0.1f, 1, kMirror);
        else if (s.homing) box(s.x, s.y, 14, 14, 0.35f, 1, kGold);
        else if (s.swirl) box(s.x, s.y, 12, 12, 0.4f, 1, kMirror);
        else if (s.bouncer) box(s.x, s.y, 12, 12, 0.25f, 1, kGold);
        else if (stings) art::Sting(canvas.At(z::shots), {s.x, s.y}, {s.dx, s.dy});
        else if (pixels) art::DeadPixel(canvas.At(z::shots), {s.x, s.y}, elapsed, static_cast<int>(i), s.fracture);
        else if (darts) art::Dart(canvas.At(z::shots), {s.x, s.y});
        else box(s.x, s.y, 11, 11, 0.1f, 1, kDanger);
    }
    if (g.drop.on) {
        const float x = g.drop.x, y = g.drop.y;
        text(x, y, g.drop.repair ? "+" : "^", 1);
        for (float a : {-1.f, 1.f}) {
            line(x + a * 16 * S, y, x, y - 16 * S, 2.2f, 0.6f);
            line(x + a * 16 * S, y, x, y + 16 * S, 2.2f, 0.6f);
        }
    }

    art::PlayerShip(canvas, g, elapsed);
    const unsigned age = elapsed - g.waveAt;
    if (age < (boss ? 530u : 950u)) {
        const auto title = g.wave == 0 ? "SECTOR ZERO" : boss ? std::string("!! ") + BossName(g.boss) + " !!" : "WAVE 0" + std::to_string(g.wave + 1);
        p.AddLabel({true, width / 2, height * 0.67f, (std::min)(1.f, arcade::Fade(age, boss ? 530 : 950) * 3), title});
    }
    if (boss && g.boss == Boss::Arachnid) art::SpiderFx(canvas,g,elapsed);
    if (boss && g.boss == Boss::Raster) art::RasterFx(canvas,g,elapsed);
    if (boss && g.boss == Boss::Glitch) art::GlitchFx(canvas,g,elapsed);
    if (boss && g.boss == Boss::Hive) art::HiveFx(canvas,g,elapsed);
    if (boss && g.boss == Boss::Coil) art::CoilFx(canvas,g,elapsed);
    if (boss && g.boss == Boss::Sentry) art::SentryFx(canvas,g,elapsed);
    return frame;
}

} // namespace sector
