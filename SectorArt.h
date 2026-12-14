#pragma once
#include "SectorZero.h"
#include "ArcadeGraphics/Backgrounds.h"
#include "ArcadeGraphics/Effects.h"

namespace sector {

constexpr unsigned kSafe = 0x73FFC0, kCorridor = 0xCA82FF;
constexpr unsigned kGold = 0xFFC961, kDanger = 0xFF796C, kMirror = 0x65DFFF;

// FNV quicksorts interface geometry by depth and may swap equal keys from one frame to the
// next, so overlapping pieces of different shades flicker. Backdrops sit below the spark glyphs (1). Gameplay
// groups live between those glyphs and the front text (5).
namespace z {
constexpr float zone = 1.25f, halo = 1.5f, beam = 1.75f, core = 2.f, backing = 2.125f;
constexpr float hull = 2.25f, frame = 2.5f, face = 2.75f, pupil = 3.f;
constexpr float adds = 3.25f, addsCore = 3.5f, addsTop = 3.625f, shots = 3.75f;
constexpr float player = 4.f, playerCore = 4.25f, hud = 4.5f, hudFill = 4.75f, veil = 4.875f;
constexpr float under = 0.125f;
}

namespace art {
using namespace arcade::gfx;

inline void PlayerShip(Canvas canvas, const Game& g, unsigned elapsed)
{
    constexpr float S = kScale;
    const Canvas c = canvas.Offset({g.ship, kDeck});
    const float alpha = elapsed < g.safeUntil && elapsed % 150 < 75 ? 0.32f : 1.f;
    const bool fast = elapsed < g.boostUntil;
    const bool webbed = InWeb(g, elapsed, g.ship);
    const float bank = std::clamp(g.velocity / 1100.f, -1.f, 1.f);
    const float pulse = 0.5f + 0.5f * std::sin(elapsed * 0.040f);
    const unsigned trim = webbed ? kMirror : 0u;
    const unsigned flameCol = webbed ? kMirror : fast ? kGold : 0u;

    // Thruster plumes flare asymmetrically into turns so lateral acceleration reads visually.
    for (float s : {-1.f, 1.f}) {
        const float thrust = 1.f - 0.32f * s * bank;
        const float len = ((fast ? 17.f : 10.f) + 4.5f * pulse) * thrust * S;
        const Point nozzle{s * 5.8f * (1.f - 0.12f * s * bank) * S, 8.5f * S + s * bank * 0.6f * S};
        const Point flameEnd{nozzle.x - bank * 2.2f * S, nozzle.y + len};
        GlowLine(c.At(z::player - 2 * z::under), nozzle, flameEnd, (fast ? 4.2f : 3.f) * S,
                 {flameCol, alpha * 0.9f, 0.5f});
        c.At(z::player - z::under).Line(nozzle, {nozzle.x - bank * 1.2f * S, nozzle.y + len * 0.72f},
                                        (fast ? 3.2f : 2.3f) * S, {flameCol, alpha, 0.92f});
    }

    // Dark hull backing keeps the silhouette sharp over bright laser grids and bursts.
    c.At(z::player - z::under).Rect({bank * 1.2f * S, -1.f * S}, 12.f * S, 18.f * S, {0, alpha, -0.82f});
    c.At(z::player - z::under).Rect({0, 4.5f * S}, 24.f * S, 8.5f * S, {0, alpha, -0.82f});

    // Swept-wing vector starfighter frame with perspective banking.
    const Point nose{bank * 3.5f * S, -19.f * S};
    const Point tailCenter{-bank * 1.2f * S, 8.5f * S};
    for (float s : {-1.f, 1.f}) {
        const float wScale = 1.f - 0.16f * s * bank;
        const float rollY = s * bank * 2.2f * S;
        const Point wingTip{s * 19.5f * wScale * S, 8.5f * S + rollY};
        const Point wingNotch{s * 14.5f * wScale * S, 11.f * S + rollY * 0.8f};
        const Point tailPod{s * 6.5f * wScale * S, 5.5f * S + rollY * 0.3f};
        const Point cannonBase{s * 13.f * wScale * S, 4.f * S + rollY * 0.6f};
        const Point cannonTip{s * 13.f * wScale * S + bank * 0.8f * S, -3.5f * S + rollY * 0.6f};
        c.At(z::player).Line(nose, wingTip, 3.6f * S, {trim, alpha, 0.58f});
        c.At(z::player).Line(wingTip, wingNotch, 3.2f * S, {trim, alpha, 0.45f});
        c.At(z::player).Line(wingNotch, tailPod, 2.8f * S, {trim, alpha, 0.30f});
        c.At(z::player).Line(tailPod, tailCenter, 2.6f * S, {trim, alpha, 0.25f});
        c.At(z::player).Line(cannonBase, cannonTip, 2.4f * S, {fast ? kGold : trim, alpha, 0.75f});
    }

    // Glowing fuselage spine and bright hitbox-centred cockpit canopy.
    c.At(z::playerCore - z::under).Line({bank * 2.6f * S, -13.f * S}, {bank * 0.6f * S, 3.f * S}, 4.5f * S,
                                        {fast ? kGold : trim, alpha, 0.85f});
    c.At(z::playerCore).Rect({0, -4.f * S}, 4.5f * S, 9.5f * S, {0, alpha, 1.f});
    if (fast)
        c.At(z::playerCore).Rect({0, 27.f}, 40.f * (g.boostUntil - elapsed) / 3800.f, 2.5f, {kGold, alpha, 0.8f});
}

} // namespace art

} // namespace sector
