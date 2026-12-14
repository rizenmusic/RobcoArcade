#pragma once

#include "HordePerkView.h"

namespace horde {

constexpr unsigned kGold = 0xFFC961;
constexpr unsigned kDanger = 0xFF796C;
constexpr unsigned kMirror = 0x65DFFF;
constexpr unsigned kMint = 0x4EFFB6;
constexpr unsigned kToxic = 0xA6FF5E;
constexpr unsigned kOrange = 0xFF9F43;
constexpr unsigned kSteel = 0x9FB7C9;
constexpr unsigned kViolet = 0xD966FF;
constexpr unsigned kGargantua = 0xFF4D6D;

// FNV quicksorts UI geometry by depth, swapping even equal keys. Keep every overlapping
// layer on a distinct depth between back sparks (1.0) and front text (5.0).
namespace z {
constexpr float arena    = 1.15f;
constexpr float puddle   = 1.30f;
constexpr float puddleR  = 1.45f;
constexpr float aura     = 1.60f;
constexpr float blood    = 1.75f;
constexpr float pickupBg = 2.00f;
constexpr float pickupIn = 2.15f;
constexpr float pickupIc = 2.30f;
constexpr float pickupAc = 2.45f;
constexpr float arms     = 2.60f;
constexpr float body     = 2.80f;
constexpr float head     = 3.05f;
constexpr float crest    = 3.25f;
constexpr float turret   = 3.45f;
constexpr float turretFx = 3.60f;
constexpr float bullet   = 3.75f;
constexpr float playerBg = 3.95f;
constexpr float playerBd = 4.10f;
constexpr float playerHd = 4.25f;
constexpr float playerFx = 4.40f;
constexpr float hudBg    = 4.55f;
constexpr float hudFg    = 4.70f;
constexpr float cross    = 4.85f;
}  // namespace z

inline arcade::Frame View(const Game& g, float width, float height,
                          const std::string& winText, const std::string& loseText,
                          const std::string& pauseHint = "[P] PAUSE",
                          bool padMode = false)
{
    arcade::Frame frame{};
    if (g.perkPicker && !g.winner) {
        perks::Draw(frame,g,width,height,padMode);
        return frame;
    }
    arcade::Painter p{frame};
    const unsigned elapsed = g.now - g.start;
    const float t = static_cast<float>(elapsed) * 0.001f;
    const float sx = width / kWidth;
    const float sy = height / kHeight;

    const auto box = [&](float x, float y, float w, float h, float white = 0.0f, float alpha = 1.0f,
                         unsigned rgb = 0, float angle = 0.0f, float depth = z::body) {
        p.AddBox({true, x * sx, y * sy, w * sx, h * sy, alpha, white, rgb, angle, depth});
    };
    const auto line = [&](float x1, float y1, float x2, float y2, float thick, float white = 0.0f,
                          float alpha = 1.0f, unsigned rgb = 0, float depth = z::arms) {
        const auto idx = p.beams;
        p.AddSegment(x1 * sx, y1 * sy, x2 * sx, y2 * sy, thick * sy, alpha, white);
        if (p.beams > idx) {
            frame.beams[idx].rgb = rgb;
            frame.beams[idx].depth = depth;
        }
    };
    const auto ring = [&](float cx, float cy, float r, int segs, float thick, float white, float alpha, unsigned rgb,
                          float phase = 0.0f, float depth = z::aura) {
        const float step = 2.0f * kPi / static_cast<float>(segs);
        for (int s = 0; s < segs; ++s) {
            const float a0 = phase + static_cast<float>(s) * step;
            const float a1 = a0 + step;
            line(cx + std::cos(a0) * r, cy + std::sin(a0) * r,
                 cx + std::cos(a1) * r, cy + std::sin(a1) * r,
                 thick, white, alpha, rgb, depth);
        }
    };
    const auto text = [&](float x, float y, const std::string& value, float white = 0.0f,
                          unsigned rgb = 0, float alpha = 1.0f, int font = 5,
                          float maxW = 0, float maxH = 0) {
        p.AddFront({true, x * sx, y * sy, alpha, white, value, rgb, font, {maxW * sx, maxH * sy}});
    };

    // Sparks behind all gameplay geometry (depth 1.0).
    const auto firstSpark = p.back;
    arcade::DrawSparks(g.sparks, g.now, p);
    for (auto i = firstSpark; i < p.back; ++i) {
        frame.back[i].x *= sx;
        frame.back[i].y *= sy;
    }

    // Victory transition: shared CONNECTING... -> ACCESS GRANTED screen.
    if (g.winner == 1) {
        const std::string extra = std::string(SpecOf(g.weapon).name) + " // " + std::to_string(g.kills) + " KILLS";
        arcade::DrawConnectTransition(p, width, height, g.now - g.overAt, winText, 0, extra, kGold);
        return frame;
    }

    // Screen shake on damage, explosions, or heavy recoil.
    if (!g.winner && elapsed < g.shakeUntil) {
        const float fade = static_cast<float>(g.shakeUntil - elapsed) / 260.0f;
        const float amp = g.shakeMag * (std::min)(1.0f, fade);
        frame.shakeX = std::sin(t * 73.0f) * amp * sx;
        frame.shakeY = std::cos(t * 61.0f) * amp * sy;
    }

    // Fullscreen HUD: wave/remaining, kills + LV, weapon/status/banner, pause hint, HP + shield.
    const int aliveCount = ActiveGhoulCount(g);
    const bool finalCleanup = g.wavesSpawned >= g.skill.waveCount && g.wavePending <= 0;
    const bool turbo = elapsed < g.turboUntil;
    const bool psycho = elapsed < g.psychoUntil;
    const bool cryo = elapsed < g.cryoUntil;
    const bool stealth = elapsed < g.stealthUntil;
    const bool surge = elapsed < g.surgeUntil;
    {
        // Fixed gutters keep the centre message steady even with six HP
        // and a shield (left edge x=770) or a long controller prompt.
        const auto status = [&](const std::string& value, float white, unsigned rgb) {
            text(453, 19, value, white, rgb, 1.f, 3, 270, 27);
        };
        if (finalCleanup) {
            text(76, 19, "Clear: " + std::to_string(aliveCount) + " left", 0.35f, kMint, 1.f, 3, 132, 26);
        } else {
            const int shownWave = (std::max)(1, g.wavesSpawned);
            text(76, 19, "Wave " + std::to_string(shownWave) + "/" + std::to_string(g.skill.waveCount), 0.f, 0u, 1.f, 3, 132, 26);
        }
        const std::string lvStr = g.perkLevel >= kMaxPerkLevel ? "Max" : ("Lv" + std::to_string(g.perkLevel));
        text(230, 19, "Kills " + std::to_string(g.kills) + "  " + lvStr, 0.f, 0u, 0.85f, 3, 152, 26);

        if (g.locked) {
            if (g.bannerText && elapsed < g.bannerUntil) {
                status(g.bannerText, 0.45f, g.bannerRgb);
            } else if (g.inPuddle && !HasPerk(g, Perk::RadChild)) {
                status("ACID BURN!", 0.45f, kToxic);
            } else if (g.radSlowed) {
                status("RAD SLOW!", 0.40f, kMint);
            } else if (psycho) {
                status("PSYCHO 2X!", 0.45f, kDanger);
            } else if (turbo) {
                status("TURBO FIRE!", 0.50f, kGold);
            } else if (surge) {
                status("BLOOD SURGE!", 0.45f, kDanger);
            } else if (stealth) {
                status("STEALTH BOY", 0.35f, kMirror);
            } else if (cryo) {
                status("CRYO FREEZE", 0.35f, kMirror);
            } else {
                const unsigned wColor = (g.weapon == Weapon::TeslaBeaton) ? kMirror
                                      : (g.weapon == Weapon::FatMan || g.weapon == Weapon::AntiMateriel ||
                                         g.weapon == Weapon::GatlingLaser) ? kGold : 0u;
                status(SpecOf(g.weapon).name, 0.f, wColor);
            }
        } else {
            status("LUCK " + std::to_string(g.luck), 0.25f, kGold);
        }

        if (!pauseHint.empty()) {
            text(678, 19, pauseHint, 0.f, 0u, 0.65f, 3, 156, 25);
        }
    }

    const float hpStep = g.maxHp >= 5 ? 19.0f : (g.maxHp == 4 ? 23.0f : 28.0f);
    const float hpWidth = g.maxHp >= 5 ? 14.0f : (g.maxHp == 4 ? 17.0f : 20.0f);
    const float hpStartX = 894.0f - static_cast<float>(g.maxHp - 1) * hpStep;
    if (g.shield > 0) {
        box(hpStartX - hpStep - 3.0f, 19.0f, hpWidth, 12.0f, 0.55f, 1.0f, kMirror, 0.0f, z::hudFg);
    }
    for (int i = 0; i < g.maxHp; ++i) {
        box(hpStartX + hpStep * static_cast<float>(i), 19.0f, hpWidth, 12.0f,
            0.30f, i < g.hp ? 1.0f : 0.16f, g.hp == 1 && i == 0 ? kDanger : 0u, 0.0f, z::hudFg);
    }
    box(kWidth / 2.0f, kHudY, kWidth, 2.0f, 0.0f, 0.28f, 0u, 0.0f, z::hudBg);
    if (g.wavesSpawned > 0) {
        const float waveFrac = finalCleanup
            ? 1.0f
            : std::clamp((static_cast<float>(g.wavesSpawned - 1) +
                          (g.waveTotal > 0 ? 1.0f - static_cast<float>(g.wavePending) / static_cast<float>(g.waveTotal) : 1.0f)) /
                         static_cast<float>((std::max)(1, g.skill.waveCount)), 0.0f, 1.0f);
        const float fill = kWidth * waveFrac;
        box(fill / 2.0f, kHudY, fill, 4.0f, 0.40f, 0.95f, finalCleanup ? kMint : kGold, 0.0f, z::hudFg);
    }
    // Bottom XP progress bar.
    box(kWidth / 2.0f, kHeight - 3.0f, kWidth, 3.0f, -0.6f, 0.35f, 0u, 0.0f, z::hudBg);
    {
        float xpFrac = 1.0f;
        if (g.perkLevel < kMaxPerkLevel) {
            const int prev = g.perkLevel > 0 ? kXpThresholds[static_cast<std::size_t>(g.perkLevel - 1)] : 0;
            const int next = kXpThresholds[static_cast<std::size_t>(g.perkLevel)];
            xpFrac = std::clamp(static_cast<float>(g.xp - prev) / static_cast<float>((std::max)(1, next - prev)), 0.0f, 1.0f);
        }
        if (xpFrac > 0.005f) {
            const float xFill = kWidth * xpFrac;
            box(xFill / 2.0f, kHeight - 3.0f, xFill, 4.0f, 0.40f, 0.92f,
                g.perkLevel >= kMaxPerkLevel ? kGold : kMirror, 0.0f, z::hudFg);
        }
    }

    // Defeat screen.
    if (g.winner == 2) {
        const float pulse = arcade::Fade(g.now - g.overAt, 300);
        box(kWidth / 2.0f, kHeight / 2.0f, kWidth, kHeight, 0.2f, 0.36f * pulse, kDanger, 0.0f, z::hudBg);
        p.AddLabel({true, width / 2.0f, height * 0.45f, 1.0f, loseText});
        text(kWidth / 2.0f, kHeight * 0.56f,
             "WAVE " + std::to_string((std::max)(1, g.wavesSpawned)) + "/" + std::to_string(g.skill.waveCount) +
             "   //   KILLS " + std::to_string(g.kills), 0.2f, kGold, 1.0f, 3);
        return frame;
    }

    // Slot machine weapon roll intro.
    if (elapsed < kSlotMs) {
        const float cx = kWidth / 2.0f;
        const float cy = (kHudY + kHeight) * 0.5f;
        const bool locked = elapsed >= kSlotSpinMs;
        std::size_t shownIdx = static_cast<std::size_t>(g.weapon);
        if (!locked) {
            const float u = static_cast<float>(elapsed) / static_cast<float>(kSlotSpinMs);
            const unsigned step = static_cast<unsigned>(u * (2.0f - u) * 20.0f);
            shownIdx = (static_cast<std::size_t>(g.weapon) + (20u - step)) % kWeaponCount;
        }
        const auto& spec = kWeapons[shownIdx];
        const unsigned accent = locked ? kGold : 0u;
        const float flash = locked ? arcade::Fade(elapsed - kSlotSpinMs, 260) : 0.0f;
        box(cx, cy, 480.0f, 168.0f, flash, 0.12f + flash * 0.22f, accent, 0.0f, z::hudBg);
        for (float s : {-1.0f, 1.0f}) {
            box(cx, cy + s * 84.0f, 480.0f, 3.0f, flash * 0.6f, 0.95f, accent, 0.0f, z::hudFg);
            box(cx + s * 240.0f, cy, 3.0f, 171.0f, flash * 0.6f, 0.95f, accent, 0.0f, z::hudFg);
        }
        p.AddLabel({true, width / 2.0f, (cy - 12.0f) * sy, 1.0f, spec.name});
        text(cx, cy - 54.0f, "WEAPON SLOT // LUCK " + std::to_string(g.luck), 0.35f, kGold, 1.0f, 3);
        text(cx, cy + 40.0f, locked ? spec.tag : "ROLLING...", locked ? 0.5f : 0.1f, locked ? kMint : 0u, 1.0f, 3);
        text(cx, 588.0f, "WASD MOVE   //   MOUSE AIM   //   CLEAR ALL WAVES", 0.12f, 0u, 0.82f, 3);
        return frame;
    }

    // Subtle arena corner markers.
    for (float sxCorner : {-1.0f, 1.0f}) {
        for (float syCorner : {-1.0f, 1.0f}) {
            const float ex = sxCorner < 0 ? 14.0f : kWidth - 14.0f;
            const float ey = syCorner < 0 ? kHudY + 14.0f : kHeight - 14.0f;
            line(ex, ey, ex - sxCorner * 22.0f, ey, 2.0f, 0.0f, 0.30f, 0u, z::arena);
            line(ex, ey, ex, ey - syCorner * 22.0f, 2.0f, 0.0f, 0.30f, 0u, z::arena);
        }
    }

    // Sniper Rifle / Anti-Materiel Rifle long-range narrow aiming sight line.
    const auto& spec = SpecOf(g.weapon);
    if (spec.sight) {
        const float ux = std::cos(g.facing), uy = std::sin(g.facing);
        float from = 0.0f, to = 0.0f;
        if (arcade::ClipLine(g.player.x, g.player.y, g.facing, 10.0f, kHudY + 6.0f, kWidth - 10.0f, kHeight - 10.0f, from, to) &&
            to > 18.0f) {
            const bool isAmr = g.weapon == Weapon::AntiMateriel;
            line(g.player.x + ux * 18.0f, g.player.y + uy * 18.0f,
                 g.player.x + ux * to, g.player.y + uy * to,
                 isAmr ? 2.2f : 1.4f, 0.25f, isAmr ? 0.38f : 0.34f, isAmr ? kGold : kDanger, z::arena);
        }
    }

    // Spitter radioactive puddles on the floor (z::puddle & z::puddleR).
    for (const auto& pd : g.puddles) {
        if (!pd.on) continue;
        const float rem = static_cast<float>(pd.until - elapsed) / static_cast<float>(kPuddleLifeMs);
        const float fade = std::clamp(rem * 3.0f, 0.0f, 1.0f);
        const float pulse = 0.5f + 0.5f * std::sin(t * 6.0f + pd.x * 0.05f);
        box(pd.x, pd.y, pd.radius * 1.25f, pd.radius * 1.25f, -0.55f, 0.42f * fade, kToxic, kPi / 4.0f, z::puddle);
        ring(pd.x, pd.y, pd.radius * (0.94f + 0.06f * pulse), 8, 2.2f, 0.30f, 0.65f * fade, kToxic, t * 0.5f, z::puddleR);
    }

    // Cryo Aura / Nuclear Winter player slowing ring (z::aura).
    if (HasPerk(g, Perk::CryoAura)) {
        const bool nw = HasPerk(g, Perk::NuclearWinter);
        const float auraR = nw ? kNuclearWinterRadius : kCryoAuraRadius;
        const float pulse = 0.5f + 0.5f * std::sin(t * 3.5f);
        ring(g.player.x, g.player.y, auraR * (0.98f + 0.02f * pulse), 12, 1.6f, 0.15f, 0.24f + 0.08f * pulse,
             nw ? kMint : kMirror, t * 0.35f, z::aura);
    }

    // Mad Bomber / Mine Dash proximity mines on the floor (z::pickupBg / z::pickupIc / z::pickupAc).
    for (const auto& m : g.mines) {
        if (!m.on) continue;
        const bool armed = elapsed >= m.armAt;
        const float blink = (armed && (elapsed / 260) % 2 == 0) ? 1.0f : 0.40f;
        box(m.x, m.y, 14.0f, 14.0f, -0.45f, 0.92f, kSteel, kPi / 4.0f, z::pickupBg);
        box(m.x, m.y, 11.0f, 11.0f, -0.70f, 0.96f, 0u, 0.0f, z::pickupIn);
        box(m.x, m.y, 5.0f, 5.0f, 0.55f, blink, armed ? kDanger : kGold, 0.0f, z::pickupAc);
    }

    // Wave spawn edge telegraphs (z::aura).
    for (const auto& tg : g.telegraphs) {
        if (!tg.on) continue;
        const float life = arcade::Fade(elapsed - tg.born, tg.duration);
        const float blink = ((elapsed / 85) % 2 == 0) ? 0.95f : 0.45f;
        ring(tg.x, tg.y, 16.0f + (1.0f - life) * 20.0f, 6, 2.6f, 0.45f, life * blink, tg.rgb, t * 3.0f, z::aura);
    }

    // Glowing One radiation slow aura rings + Volatile/Leaper/Matriarch telegraphs (z::aura).
    for (const auto& gh : g.ghouls) {
        if (!gh.alive) continue;
        if (gh.kind == GhoulKind::Glowing) {
            const float pulse = 0.5f + 0.5f * std::sin(t * 7.5f + gh.stride);
            const float r = kGlowingAuraRadius * (0.94f + 0.06f * pulse);
            ring(gh.x, gh.y, r, 8, 2.0f + pulse * 1.2f, 0.35f, g.radSlowed ? 0.62f : 0.34f, kMint, t * 0.7f, z::aura);
        } else if (gh.kind == GhoulKind::Volatile && gh.state == 1) {
            const float dur = static_cast<float>((std::max)(1u, gh.stateEnd - gh.stateAt));
            const float u = std::clamp(static_cast<float>(elapsed - gh.stateAt) / dur, 0.0f, 1.0f);
            ring(gh.x, gh.y, kVolatileBlastRadius, 8, 2.5f, 0.4f, 0.65f, kOrange, 0.0f, z::aura);
            ring(gh.x, gh.y, kVolatileBlastRadius * u, 6, 3.0f, 0.6f, 0.75f, kDanger, 0.0f, z::aura);
        } else if (gh.kind == GhoulKind::Leaper && gh.state == 1) {
            const float blink = ((elapsed / 70) % 2 == 0) ? 0.9f : 0.45f;
            line(gh.x, gh.y, gh.x + gh.aimX * 145.0f, gh.y + gh.aimY * 145.0f, 2.6f, 0.4f, blink, kGold, z::aura);
        } else if (gh.kind == GhoulKind::Matriarch && gh.state == 1) {
            const float pulse = 0.5f + 0.5f * std::sin(t * 28.0f);
            ring(gh.x, gh.y, gh.radius + 12.0f + pulse * 8.0f, 6, 2.5f, 0.5f, 0.85f, kViolet, t * 2.0f, z::aura);
        }
    }

    // Reaver thrown bombs (z::aura for rings, z::bullet for projectile).
    for (const auto& bomb : g.bombs) {
        if (!bomb.on) continue;
        const bool landed = elapsed >= bomb.landAt;
        const float fuseDur = static_cast<float>((std::max)(1u, bomb.detonateAt - bomb.landAt));
        const float u = landed ? std::clamp(static_cast<float>(elapsed - bomb.landAt) / fuseDur, 0.0f, 1.0f) : 0.0f;
        const float blink = (u > 0.65f && (elapsed / 65) % 2 == 0) ? 1.0f : 0.68f;
        ring(bomb.tx, bomb.ty, bomb.radius, 8, 2.4f, 0.35f, blink, landed ? kToxic : kOrange, 0.0f, z::aura);
        if (landed) {
            ring(bomb.tx, bomb.ty, (std::max)(6.0f, bomb.radius * u), 6, 2.8f, 0.55f, 0.85f, kDanger, 0.0f, z::aura);
            box(bomb.tx, bomb.ty, 9.0f + 5.0f * u, 9.0f + 5.0f * u, 0.5f, 0.95f, kToxic, t * 5.0f, z::bullet);
        } else {
            const float flightDur = static_cast<float>((std::max)(1u, bomb.landAt - bomb.born));
            const float fu = std::clamp(static_cast<float>(elapsed - bomb.born) / flightDur, 0.0f, 1.0f);
            const float bx = bomb.sx + (bomb.tx - bomb.sx) * fu;
            const float by = bomb.sy + (bomb.ty - bomb.sy) * fu - std::sin(fu * kPi) * 28.0f;
            box(bx, by, 10.0f, 10.0f, 0.6f, 1.0f, kToxic, t * 8.0f, z::bullet);
        }
    }

    // Boomers airstrike target telegraphs (z::aura).
    for (const auto& st : g.airstrikes) {
        if (!st.on) continue;
        const float dur = static_cast<float>((std::max)(1u, st.detonateAt - st.born));
        const float u = std::clamp(static_cast<float>(elapsed - st.born) / dur, 0.0f, 1.0f);
        const float blink = ((elapsed / 60) % 2 == 0) ? 0.95f : 0.55f;
        ring(st.x, st.y, st.radius, 10, 2.4f, 0.45f, blink, kDanger, t * 2.0f, z::aura);
        ring(st.x, st.y, (std::max)(8.0f, st.radius * (1.0f - u)), 8, 2.8f, 0.65f, 0.90f, kGold, -t * 3.0f, z::aura);
        line(st.x - 14.0f, st.y, st.x + 14.0f, st.y, 2.2f, 0.75f, 0.95f, kGold, z::aura);
        line(st.x, st.y - 14.0f, st.x, st.y + 14.0f, 2.2f, 0.75f, 0.95f, kGold, z::aura);
    }

    // Blast shockwaves (z::aura).
    for (const auto& bl : g.blasts) {
        if (!bl.on) continue;
        const float u = static_cast<float>(elapsed - bl.at) / static_cast<float>(bl.duration);
        const float r = bl.radius * (0.28f + 0.72f * u);
        const float alpha = (std::max)(0.0f, 1.0f - u);
        ring(bl.x, bl.y, r, 8, 3.0f + 4.0f * alpha, 0.5f * alpha, alpha, bl.rgb, 0.0f, z::aura);
    }

    // Instant laser / Tesla-Beaton / ED-E / Boone / Victor beam flashes (z::bullet).
    for (const auto& bf : g.beams) {
        if (!bf.on) continue;
        const unsigned dur = bf.boone ? 180u : 115u;
        const float alpha = arcade::Fade(elapsed - bf.at, dur);
        if (alpha <= 0.0f) continue;
        const unsigned bCol = bf.boone ? kGold : bf.victor ? kOrange : (bf.ede || bf.tesla) ? kMirror : (bf.psycho ? kOrange : kDanger);
        const float bThick = bf.tesla ? 9.5f : bf.boone ? 5.5f : bf.victor ? 5.2f : bf.ede ? 4.5f : (bf.psycho ? 8.0f : 6.0f);
        line(bf.x1, bf.y1, bf.x2, bf.y2, bThick * alpha + 1.5f, 0.5f, alpha, bCol, z::bullet);
        line(bf.x1, bf.y1, bf.x2, bf.y2, bf.tesla ? 3.0f : 2.0f, 1.0f, alpha, 0u, z::bullet + 0.05f);
    }

    // Directional blood / radioactive droplets behind hit ghouls (z::blood).
    for (const auto& d : g.blood) {
        if (!d.on) continue;
        const float life = arcade::Fade(elapsed - d.born, d.life);
        const float spd = std::hypot(d.vx, d.vy);
        const float ang = spd > 4.0f ? std::atan2(d.vy, d.vx) : 0.0f;
        const float stretch = 1.0f + (std::min)(1.8f, spd / 150.0f);
        box(d.x, d.y, d.size * stretch, d.size, 0.12f * life, 0.90f * life, d.rgb, ang, z::blood);
    }

    // Deployed Sentry Turret (z::turret & z::turretFx).
    if (g.turret.on) {
        const float tx = g.turret.x, ty = g.turret.y;
        const float ux = std::cos(g.turret.facing), uy = std::sin(g.turret.facing);
        line(tx, ty, tx + ux * 16.0f, ty + uy * 16.0f, 3.6f, 0.6f, 0.95f, kMirror, z::turret);
        box(tx, ty, 14.0f, 14.0f, 0.25f, 0.95f, kGold, kPi / 4.0f, z::turret + 0.05f);
        if (g.turret.flashAt && elapsed - g.turret.flashAt < 50) {
            box(tx + ux * 19.0f, ty + uy * 19.0f, 7.0f, 7.0f, 0.85f, 0.95f, kMirror, 0.0f, z::turretFx);
        }
        const float maxDur = static_cast<float>(HasPerk(g, Perk::ChemResistant) ? (kTurretMs * 3u) / 2u : kTurretMs);
        const float rem = static_cast<float>(g.turret.until - elapsed) / maxDur;
        box(tx, ty - 15.0f, 18.0f * std::clamp(rem, 0.0f, 1.0f), 2.5f, 0.4f, 0.9f, kMirror, 0.0f, z::turretFx);
    }

    // ED-E My Love eyebot companion (z::turret & z::turretFx).
    if (HasPerk(g, Perk::EdeMyLove)) {
        const float ex = g.ede.x;
        const float ey = g.ede.y + std::sin(t * 5.2f) * 2.4f;
        const float ux = std::cos(g.edeFacing), uy = std::sin(g.edeFacing);
        line(ex - 4.0f, ey - 6.0f, ex - 9.0f, ey - 13.0f, 1.6f, 0.4f, 0.85f, kSteel, z::turret);
        line(ex + 4.0f, ey - 6.0f, ex + 9.0f, ey - 13.0f, 1.6f, 0.4f, 0.85f, kSteel, z::turret);
        box(ex, ey, 13.0f, 13.0f, 0.20f, 0.96f, kSteel, kPi / 4.0f, z::turret + 0.04f);
        box(ex + ux * 4.0f, ey + uy * 4.0f, 5.5f, 5.5f, 0.80f, 1.0f, kMirror, g.edeFacing, z::turretFx);
        if (g.edeFlashAt && elapsed - g.edeFlashAt < 65) {
            box(ex + ux * 9.0f, ey + uy * 9.0f, 7.0f, 7.0f, 0.90f, 0.95f, kMirror, 0.0f, z::turretFx + 0.03f);
        }
    }

    // Victor Securitron companion (z::turret & z::turretFx).
    if (HasPerk(g, Perk::Victor) && g.victor.alive) {
        const float vx = g.victor.x;
        const float vy = g.victor.y;
        const float ux = std::cos(g.victor.facing), uy = std::sin(g.victor.facing);
        const float px = -uy, py = ux;
        const bool vFlash = g.victor.hitAt && elapsed - g.victor.hitAt < 100u;
        const float vAlpha = (elapsed < g.victor.safeUntil && !vFlash && (elapsed / 80) % 2 == 0) ? 0.55f : 1.0f;
        // Twin shoulder weapon pods + steel chassis + glowing cowboy CRT screen.
        box(vx + px * 11.0f, vy + py * 11.0f, 9.0f, 5.0f, vFlash ? 1.0f : 0.40f, vAlpha, kOrange, g.victor.facing, z::turret);
        box(vx - px * 11.0f, vy - py * 11.0f, 9.0f, 5.0f, vFlash ? 1.0f : 0.40f, vAlpha, kOrange, g.victor.facing, z::turret);
        box(vx, vy, 19.0f, 19.0f, vFlash ? 1.0f : 0.22f, vAlpha, kSteel, g.victor.facing, z::turret + 0.04f);
        box(vx + ux * 3.5f, vy + uy * 3.5f, 10.0f, 10.0f, 0.75f, vAlpha, kMint, g.victor.facing, z::turretFx);
        if (g.victor.flashAt && elapsed - g.victor.flashAt < 75u) {
            box(vx + ux * 15.0f, vy + uy * 15.0f, 9.0f, 9.0f, 0.90f, 0.95f, kOrange, kPi / 4.0f, z::turretFx + 0.03f);
        }
        if (g.victor.shield > 0) {
            ring(vx, vy, kVictorRadius + 6.0f, 8, 2.0f, 0.45f, 0.72f, kMirror, t * 2.0f, z::turretFx + 0.04f);
        }
        // Victor HP bar.
        const float hpFrac = static_cast<float>(g.victor.hp) / static_cast<float>((std::max)(1, g.victor.maxHp));
        box(vx, vy - 19.0f, 26.0f, 3.5f, -0.75f, 0.75f, 0u, 0.0f, z::turretFx + 0.02f);
        box(vx - 13.0f * (1.0f - hpFrac), vy - 19.0f, 26.0f * std::clamp(hpFrac, 0.0f, 1.0f), 3.5f,
            0.45f, 0.95f, g.victor.hp <= 2 ? kDanger : kOrange, 0.0f, z::turretFx + 0.05f);
    }

    // Pickup drops: strictly layered depths (z::pickupBg < z::pickupIn < z::pickupIc < z::pickupAc).
    for (const auto& pk : g.pickups) {
        if (!pk.on) continue;
        const float px = pk.x;
        const float py = pk.y + std::sin(t * 4.5f + px * 0.05f) * 1.5f;
        const float blink = (elapsed - pk.born > 7600u && (elapsed / 120) % 2 == 0) ? 0.30f : 1.0f;
        box(px, py, 24.0f, 24.0f, -0.35f, 0.88f * blink, 0u, 0.0f, z::pickupBg);
        box(px, py, 21.0f, 21.0f, -0.82f, 0.96f * blink, 0u, 0.0f, z::pickupIn);
        switch (pk.kind) {
        case PickupKind::Stimpak:
            box(px, py, 13.0f, 4.2f, 0.45f, blink, 0u, 0.0f, z::pickupIc);
            box(px, py, 4.2f, 13.0f, 0.45f, blink, 0u, 0.0f, z::pickupIc + 0.03f);
            box(px, py, 4.5f, 4.5f, 0.35f, blink, kMint, 0.0f, z::pickupAc);
            break;
        case PickupKind::Turbo:
            box(px - 3.5f, py - 2.8f, 7.5f, 2.5f, 0.35f, blink, 0u, 0.65f, z::pickupIc);
            box(px - 3.5f, py + 2.8f, 7.5f, 2.5f, 0.35f, blink, 0u, -0.65f, z::pickupIc);
            box(px + 3.0f, py - 2.8f, 7.5f, 2.6f, 0.35f, blink, kGold, 0.65f, z::pickupAc);
            box(px + 3.0f, py + 2.8f, 7.5f, 2.6f, 0.35f, blink, kGold, -0.65f, z::pickupAc);
            break;
        case PickupKind::Pulse:
            box(px, py, 13.5f, 13.5f, 0.25f, blink, 0u, kPi / 4.0f, z::pickupIc);
            box(px, py, 9.0f, 9.0f, -0.80f, blink, 0u, kPi / 4.0f, z::pickupIc + 0.05f);
            box(px, py, 5.2f, 5.2f, 0.45f, blink, kMirror, kPi / 4.0f, z::pickupAc);
            break;
        case PickupKind::Psycho:
            box(px, py, 11.0f, 5.0f, 0.35f, blink, 0u, -0.78f, z::pickupIc);
            box(px - 5.2f, py + 5.2f, 5.5f, 2.4f, 0.25f, blink, kDanger, 0.78f, z::pickupAc);
            box(px + 5.2f, py - 5.2f, 6.5f, 2.0f, 0.40f, blink, kDanger, -0.78f, z::pickupAc);
            break;
        case PickupKind::Cryo:
            box(px, py, 15.0f, 2.2f, 0.50f, blink, 0u, 0.0f, z::pickupIc);
            box(px, py, 15.0f, 2.2f, 0.50f, blink, 0u, kPi / 3.0f, z::pickupIc + 0.02f);
            box(px, py, 15.0f, 2.2f, 0.50f, blink, 0u, -kPi / 3.0f, z::pickupIc + 0.04f);
            box(px, py, 5.0f, 5.0f, 0.40f, blink, kMirror, kPi / 4.0f, z::pickupAc);
            break;
        case PickupKind::WeaponDrop:
            box(px + 1.5f, py - 1.5f, 15.0f, 3.0f, 0.55f, blink, 0u, 0.0f, z::pickupIc);
            box(px - 5.0f, py + 2.5f, 6.5f, 3.2f, 0.35f, blink, 0u, -0.45f, z::pickupIc);
            box(px + 1.0f, py + 2.5f, 3.0f, 4.5f, 0.25f, blink, 0u, 0.25f, z::pickupIc);
            box(px - 0.5f, py - 1.5f, 5.5f, 3.2f, 0.35f, blink, kGold, 0.0f, z::pickupAc);
            break;
        case PickupKind::Turret:
            box(px - 3.5f, py + 4.5f, 7.5f, 2.4f, 0.30f, blink, 0u, -1.05f, z::pickupIc);
            box(px + 3.5f, py + 4.5f, 7.5f, 2.4f, 0.30f, blink, 0u, 1.05f, z::pickupIc);
            box(px, py - 2.0f, 9.5f, 6.5f, 0.45f, blink, 0u, 0.0f, z::pickupIc + 0.04f);
            box(px + 6.0f, py - 2.5f, 6.5f, 2.4f, 0.55f, blink, 0u, 0.0f, z::pickupIc + 0.04f);
            box(px + 2.0f, py - 2.0f, 3.4f, 3.4f, 0.45f, blink, kOrange, 0.0f, z::pickupAc);
            break;
        case PickupKind::StealthBoy:
            box(px, py, 14.0f, 7.5f, 0.25f, 0.85f * blink, 0u, 0.0f, z::pickupIc);
            box(px, py, 5.2f, 5.2f, 0.35f, blink, kMirror, kPi / 4.0f, z::pickupIc + 0.05f);
            box(px, py, 16.0f, 2.2f, 0.55f, blink, 0u, -0.72f, z::pickupAc);
            break;
        case PickupKind::Quantum:
            box(px, py + 2.5f, 8.5f, 11.0f, 0.35f, blink, 0u, 0.0f, z::pickupIc);
            box(px, py - 5.5f, 4.2f, 6.0f, 0.45f, blink, 0u, 0.0f, z::pickupIc);
            box(px, py - 8.5f, 5.5f, 2.0f, 0.65f, blink, 0u, 0.0f, z::pickupIc + 0.04f);
            box(px, py + 3.0f, 5.5f, 7.5f, 0.45f, blink, kMirror, 0.0f, z::pickupAc);
            break;
        }
    }

    // Ghouls: 12 distinct silhouettes & colors with strict depth separation (arms < body < head < crest)
    // so heads/cores NEVER z-flicker under FNV's unstable depth quicksort.
    for (const auto& gh : g.ghouls) {
        if (!gh.alive) continue;
        const bool flash = gh.hitAt && elapsed - gh.hitAt < 75;
        unsigned color = 0u;
        switch (gh.kind) {
        case GhoulKind::Feral:     color = 0u;         break;
        case GhoulKind::Runner:    color = kGold;      break;
        case GhoulKind::Flanker:   color = kMirror;    break;
        case GhoulKind::Leaper:    color = kOrange;    break;
        case GhoulKind::Glowing:   color = kMint;      break;
        case GhoulKind::Volatile:  color = kToxic;     break;
        case GhoulKind::Spitter:   color = kToxic;     break;
        case GhoulKind::Armored:   color = kSteel;     break;
        case GhoulKind::Reaver:    color = kDanger;    break;
        case GhoulKind::Matriarch: color = kViolet;    break;
        case GhoulKind::Swarmer:   color = kViolet;    break;
        case GhoulKind::Gargantua: color = kGargantua; break;
        }
        if (cryo && !flash) color = kMirror;

        const float ux = std::cos(gh.angle), uy = std::sin(gh.angle);
        const float px = -uy, py = ux;
        const float sway = std::sin(gh.stride) * (gh.kind == GhoulKind::Gargantua ? 5.5f : 3.8f);

        // 1. Arms / appendages (z::arms). Swarmers skip arms to stay compact and save beams.
        if (gh.kind != GhoulKind::Swarmer) {
            const float armLen = gh.radius + (gh.kind == GhoulKind::Gargantua ? 9.0f
                                            : gh.kind == GhoulKind::Leaper ? 8.5f
                                            : gh.kind == GhoulKind::Spitter ? 4.5f : 5.5f);
            const float armThick = gh.kind == GhoulKind::Gargantua ? 6.0f
                                 : (gh.kind == GhoulKind::Armored || gh.kind == GhoulKind::Reaver ||
                                    gh.kind == GhoulKind::Matriarch) ? 4.6f : 3.0f;
            const float shoulder = gh.kind == GhoulKind::Runner ? 0.50f : 0.68f;
            const float sweep = gh.kind == GhoulKind::Flanker ? 5.0f : -2.0f;
            for (float side : {-1.0f, 1.0f}) {
                const float sx0 = gh.x + px * side * (gh.radius * shoulder);
                const float sy0 = gh.y + py * side * (gh.radius * shoulder);
                const float sx1 = sx0 + ux * (armLen + side * sway) + px * side * sweep;
                const float sy1 = sy0 + uy * (armLen + side * sway) + py * side * sweep;
                line(sx0, sy0, sx1, sy1, armThick, flash ? 1.0f : 0.15f, 0.92f, color, z::arms);
            }
        }

        // 2. Body + distinct head/core/carapace silhouette (z::body < z::head < z::crest).
        const float base = gh.radius * 1.45f;
        const float bodyWhite = flash ? 1.0f : 0.06f;

        switch (gh.kind) {
        case GhoulKind::Swarmer:
            // Tiny fast violet dart.
            box(gh.x, gh.y, base * 1.15f, base * 0.72f, flash ? 1.0f : 0.25f, 0.95f, color, gh.angle, z::body);
            box(gh.x + ux * 2.5f, gh.y + uy * 2.5f, 4.2f, 4.2f, 0.70f, 0.95f, color, gh.angle + kPi / 4.0f, z::head);
            break;

        case GhoulKind::Runner:
            // Lean forward-leaning gold sprinter.
            box(gh.x, gh.y, base * 1.25f, base * 0.68f, bodyWhite, 0.94f, color, gh.angle, z::body);
            box(gh.x + ux * 3.5f, gh.y + uy * 3.5f, base * 0.52f, base * 0.52f, 0.55f, 0.98f, color, gh.angle, z::head);
            break;

        case GhoulKind::Flanker:
            // Sleek cyan predator diamond with bright chevron crest.
            box(gh.x, gh.y, base * 0.95f, base * 0.95f, bodyWhite, 0.94f, color, gh.angle + kPi / 4.0f, z::body);
            box(gh.x + ux * 3.0f, gh.y + uy * 3.0f, base * 0.55f, base * 0.36f, 0.70f, 0.98f, color, gh.angle, z::head);
            break;

        case GhoulKind::Leaper: {
            // Wide crouched orange pouncer with bright dorsal stripe.
            const float crouch = gh.state == 1 ? 1.22f : 1.0f;
            box(gh.x, gh.y, base * 0.80f, base * 1.22f * crouch, bodyWhite, 0.94f, color, gh.angle, z::body);
            box(gh.x + ux * 3.0f, gh.y + uy * 3.0f, base * 0.55f, base * 0.45f, 0.45f, 0.98f, kGold, gh.angle, z::head);
            break;
        }

        case GhoulKind::Glowing: {
            // Glowing One: dark-mint shell + pulsing bright radioactive diamond core.
            const float glowPulse = 0.45f + 0.35f * std::sin(t * 8.0f + gh.stride);
            box(gh.x, gh.y, base, base, flash ? 1.0f : -0.15f, 0.94f, color, gh.angle, z::body);
            box(gh.x, gh.y, base * 0.62f, base * 0.62f, flash ? 1.0f : glowPulse, 0.98f, kMint, gh.angle + kPi / 4.0f, z::head);
            break;
        }

        case GhoulKind::Volatile: {
            // Bulbous toxic bomber with blinking orange/danger core.
            const float swell = gh.state == 1 ? (1.0f + 0.35f * (0.5f + 0.5f * std::sin(t * 36.0f))) : 1.0f;
            box(gh.x, gh.y, base * 1.08f * swell, base * 1.08f * swell, bodyWhite, 0.94f, color, gh.angle, z::body);
            box(gh.x, gh.y, base * 0.62f * swell, base * 0.62f * swell, 0.60f, 0.98f,
                gh.state == 1 ? kDanger : kOrange, gh.angle + kPi / 4.0f, z::head);
            break;
        }

        case GhoulKind::Spitter:
            // Acid Spitter: dark hunched torso + bright bulbous lime venom sac behind head.
            box(gh.x, gh.y, base * 1.10f, base * 0.84f, flash ? 1.0f : -0.25f, 0.95f, kMint, gh.angle, z::body);
            box(gh.x - ux * 3.0f, gh.y - uy * 3.0f, base * 0.64f, base * 0.64f, 0.55f, 0.98f, kToxic, gh.angle + kPi / 4.0f, z::head);
            break;

        case GhoulKind::Armored:
            // Armored Trooper: broad rectangular steel shoulders + dark helmet + bright visor slit.
            box(gh.x, gh.y, base * 0.82f, base * 1.24f, flash ? 1.0f : -0.12f, 0.96f, color, gh.angle, z::body);
            box(gh.x + ux * 1.5f, gh.y + uy * 1.5f, base * 0.56f, base * 0.64f, flash ? 1.0f : 0.28f, 0.98f, color, gh.angle, z::head);
            box(gh.x + ux * 5.0f, gh.y + uy * 5.0f, 3.0f, base * 0.44f, 0.80f, 0.98f, kMirror, gh.angle, z::crest);
            break;

        case GhoulKind::Reaver:
            // Reaver: heavy crimson chestplate + dark combat helm + glowing toxic bomb canister.
            box(gh.x, gh.y, base * 0.95f, base * 1.18f, bodyWhite, 0.95f, color, gh.angle, z::body);
            box(gh.x + ux * 1.5f, gh.y + uy * 1.5f, base * 0.54f, base * 0.54f, flash ? 1.0f : -0.35f, 0.98f, color, gh.angle, z::head);
            box(gh.x - ux * 3.5f + px * 5.0f, gh.y - uy * 3.5f + py * 5.0f, 6.5f, 6.5f, 0.55f, 0.98f, kToxic, t * 3.0f, z::crest);
            break;

        case GhoulKind::Matriarch: {
            // Broodmother: huge violet hex-like double carapace + pulsing magenta core.
            const float pulse = 0.5f + 0.5f * std::sin(t * 7.0f + gh.stride);
            box(gh.x, gh.y, base * 1.08f, base * 1.08f, flash ? 1.0f : -0.22f, 0.95f, color, gh.angle, z::body);
            box(gh.x, gh.y, base * 0.88f, base * 0.88f, flash ? 1.0f : 0.15f, 0.96f, color, gh.angle + kPi / 4.0f, z::head);
            box(gh.x, gh.y, base * (0.36f + 0.10f * pulse), base * (0.36f + 0.10f * pulse), 0.75f, 0.98f, kViolet, gh.angle, z::crest);
            break;
        }

        case GhoulKind::Gargantua:
            // Massive crimson-rose brute with broad armored torso + horned skull diamond + glowing eyes.
            box(gh.x, gh.y, base * 0.95f, base * 1.20f, bodyWhite, 0.96f, color, gh.angle, z::body);
            box(gh.x + ux * 2.0f, gh.y + uy * 2.0f, base * 0.62f, base * 0.62f, flash ? 1.0f : 0.25f, 0.98f, kDanger, gh.angle + kPi / 4.0f, z::head);
            box(gh.x + ux * 6.5f, gh.y + uy * 6.5f, 4.5f, base * 0.42f, 0.85f, 0.98f, kGold, gh.angle, z::crest);
            break;

        case GhoulKind::Feral:
        default:
            // Classic feral shambler: hunched torso + distinct darker skull/head on top.
            box(gh.x, gh.y, base * 0.92f, base * 1.05f, bodyWhite, 0.94f, color, gh.angle, z::body);
            box(gh.x + ux * 2.5f, gh.y + uy * 2.5f, base * 0.50f, base * 0.50f, flash ? 1.0f : 0.36f, 0.98f, color, gh.angle, z::head);
            break;
        }

        // Tesla shock indicator on z::crest + 0.05f.
        if (gh.teslaTicks > 0 && (elapsed / 85) % 2 == 0) {
            box(gh.x, gh.y, base * 0.44f, base * 0.44f, 0.85f, 0.95f, kMirror, t * 14.0f, z::crest + 0.05f);
        }

        // HP bar on z::crest + 0.08f.
        if (gh.maxHp > 1 && (gh.hp < gh.maxHp || gh.kind == GhoulKind::Gargantua || gh.kind == GhoulKind::Matriarch)) {
            const float barMax = (gh.kind == GhoulKind::Gargantua || gh.kind == GhoulKind::Matriarch) ? 36.0f : 22.0f;
            const float w = barMax * static_cast<float>(gh.hp) / static_cast<float>(gh.maxHp);
            box(gh.x, gh.y - gh.radius - 7.0f, w, 3.0f, 0.4f, 0.92f, color, 0.0f, z::crest + 0.08f);
        }
    }

    // Spitter acid projectiles (z::bullet).
    for (const auto& sp : g.spits) {
        if (!sp.on) continue;
        const float ang = std::atan2(sp.vy, sp.vx);
        box(sp.x, sp.y, 11.0f, 7.0f, 0.45f, 1.0f, kToxic, ang, z::bullet);
    }

    // Bullets / projectiles (z::bullet).
    for (const auto& b : g.bullets) {
        if (!b.on) continue;
        const float ang = std::atan2(b.dy, b.dx);
        if (b.nuke) {
            box(b.x, b.y, 12.0f, 12.0f, 0.4f, 1.0f, kGold, ang, z::bullet);
        } else if (b.missile) {
            box(b.x, b.y, 16.0f, 5.5f, 0.35f, 1.0f, 0u, ang, z::bullet);
            box(b.x - std::cos(ang) * 8.0f, b.y - std::sin(ang) * 8.0f, 6.5f, 4.5f, 0.65f, 0.95f, kOrange, ang, z::bullet - 0.05f);
        } else if (b.grenade) {
            box(b.x, b.y, 9.0f, 6.5f, 0.35f, 1.0f, b.psycho ? kDanger : kGold, ang + b.traveled * 0.04f, z::bullet);
        } else if (b.gatling) {
            box(b.x, b.y, 13.0f, 3.4f, 0.55f, 1.0f, b.psycho ? kOrange : kDanger, ang, z::bullet);
        } else if (b.amr) {
            box(b.x, b.y, 18.0f, 8.5f, 0.65f, 1.0f, b.psycho ? kDanger : kGold, ang, z::bullet);
        } else if (b.sniper) {
            box(b.x, b.y, 15.0f, 3.2f, 0.85f, 1.0f, b.psycho ? kDanger : kGold, ang, z::bullet);
        } else if (b.plasma) {
            box(b.x, b.y, 9.0f, 9.0f, 0.45f, 1.0f, b.psycho ? kOrange : kMint, kPi / 4.0f, z::bullet);
        } else if (b.flame) {
            box(b.x, b.y, 8.0f, 8.0f, 0.3f, 0.85f, b.psycho ? kDanger : kGold, 0.0f, z::bullet);
        } else if (b.turret) {
            box(b.x, b.y, 7.0f, 3.2f, 0.7f, 1.0f, kMirror, ang, z::bullet);
        } else {
            box(b.x, b.y, b.crit ? 10.0f : 7.0f, b.crit ? 4.8f : 3.5f, 0.85f, 1.0f,
                b.crit ? kGold : (b.psycho ? kDanger : 0u), ang, z::bullet);
        }
    }

    // Player: strictly layered (barrel/shield z::playerBg < body z::playerBd < head z::playerHd < flash z::playerFx).
    const bool dashing = elapsed < g.dashUntil;
    float pAlpha = elapsed < g.safeUntil && !dashing && (elapsed / 80) % 2 == 0 ? 0.32f : 1.0f;
    if (stealth) pAlpha *= 0.42f;
    const unsigned pColor = dashing ? kOrange : stealth ? kMirror : (g.inPuddle ? kToxic : (g.radSlowed ? kMint : 0u));
    const float ux = std::cos(g.facing), uy = std::sin(g.facing);
    const float barrelLen = (g.weapon == Weapon::Sniper || g.weapon == Weapon::AntiMateriel ||
                             g.weapon == Weapon::MissileLauncher || g.weapon == Weapon::TeslaBeaton) ? 24.0f : 18.0f;
    const float barrelThick = (g.weapon == Weapon::AntiMateriel || g.weapon == Weapon::MissileLauncher ||
                               g.weapon == Weapon::FatMan || g.weapon == Weapon::TeslaBeaton ||
                               g.weapon == Weapon::GatlingLaser) ? 5.2f : 4.0f;
    line(g.player.x, g.player.y, g.player.x + ux * barrelLen, g.player.y + uy * barrelLen,
         barrelThick, 0.55f, pAlpha, psycho ? kDanger : (turbo ? kGold : pColor), z::playerBg);
    if (dashing) {
        box(g.player.x - g.dashDirX * 12.0f, g.player.y - g.dashDirY * 12.0f, 14.0f, 14.0f, 0.35f, 0.45f, kOrange, g.facing, z::playerBg);
    }
    box(g.player.x, g.player.y, 16.0f, 16.0f, 0.25f, pAlpha, pColor, g.facing, z::playerBd);
    box(g.player.x, g.player.y, 7.5f, 7.5f, 0.95f, pAlpha, pColor, g.facing, z::playerHd);
    if (g.shield > 0) {
        ring(g.player.x, g.player.y, kPlayerRadius + 7.5f, 6, 2.0f, 0.45f, 0.75f, kMirror, t * 2.2f, z::playerBg);
    }
    if (HasPerk(g, Perk::JetDash)) {
        const float readyFrac = elapsed >= g.dashReadyAt
            ? 1.0f
            : 1.0f - static_cast<float>(g.dashReadyAt - elapsed) / static_cast<float>(kDashCooldownMs);
        box(g.player.x, g.player.y + 18.0f, 20.0f * std::clamp(readyFrac, 0.0f, 1.0f), 2.5f,
            readyFrac >= 1.0f ? 0.5f : 0.1f, readyFrac >= 1.0f ? 0.85f : 0.55f,
            readyFrac >= 1.0f ? kOrange : kSteel, 0.0f, z::playerFx);
    }
    if (g.flashAt && elapsed - g.flashAt < 55) {
        const float fsz = g.weapon == Weapon::AntiMateriel ? 13.0f : 9.0f;
        box(g.player.x + ux * (barrelLen + 3.0f), g.player.y + uy * (barrelLen + 3.0f),
            fsz, fsz, 0.8f, 0.95f, psycho ? kDanger : kGold, g.facing + kPi / 4.0f, z::playerFx);
    }

    // Aim crosshair.
    {
        const float ax = g.aim.x, ay = g.aim.y;
        const unsigned crossColor = spec.sight ? kDanger : kGold;
        box(ax - 8.0f, ay, 6.0f, 2.0f, 0.45f, 0.9f, crossColor, 0.0f, z::cross);
        box(ax + 8.0f, ay, 6.0f, 2.0f, 0.45f, 0.9f, crossColor, 0.0f, z::cross);
        box(ax, ay - 8.0f, 2.0f, 6.0f, 0.45f, 0.9f, crossColor, 0.0f, z::cross);
        box(ax, ay + 8.0f, 2.0f, 6.0f, 0.45f, 0.9f, crossColor, 0.0f, z::cross);
    }

    return frame;
}

}  // namespace horde
