#pragma once
#include "SectorWaves.h"
#include "ArcadeFeedback.h"

namespace sector {

namespace sfx = arcade::sfx;

enum class Laser { Grid, Hunt, Crush, Sweep, Scissor, Corridor };
constexpr int kLaserModes = 6;
constexpr float kLane = kWidth / 7;
constexpr float kColumn = kWidth / 4;
constexpr unsigned kCrushWarn = 560, kCrushClose = kCrushWarn + 950, kCrushOpen = 490;
constexpr unsigned kGridFlash = 220, kRayFlash = 135;
constexpr unsigned kScissorWarn = 800, kCorridorRamp = 320;
constexpr float kEdgeRoom = 40.f;
struct Band { float x = 0, y = 0, halfGap = 0; };

struct Raster {
    std::array<Laser, kLaserModes> order{Laser::Grid, Laser::Hunt, Laser::Crush, Laser::Sweep, Laser::Scissor, Laser::Corridor};
    int index = -1;
    unsigned start = 0, next = 0, duration = 0;
    int count = 0, locked = -1, offset = 0, direction = 1;
    unsigned period = 0;
    bool active = false, fired = false, tracking = false, flash = false;
    bool edges = false, ray = false;
    bool scissor = false, scissorHot = false;
    float scissorA = 0, scissorB = 0, scissorRadius = 18;
    float aim = 0, wall = 0, radius = 0;
    std::array<Band, 4> bands{};
    Laser mode() const { return order[index]; }
    bool gap(int lane) const {
        const int n = (lane - offset + 7) % 7;
        return n == 0 || n == 3;
    }
};

// The lock still controls RASTER's movement and health independently of laser tempo.
constexpr int LaserLevel(int level)
{
    constexpr int tempo[] = {2, 3, 3, 3, 4};
    return tempo[level];
}

template<class Random>
void StartLaser(Raster& r, unsigned now, int level, bool angry, Random& random)
{
    level = LaserLevel(level);
    const Laser last = r.index < 0 ? Laser::Grid : r.mode();
    if (++r.index == kLaserModes) {
        r.index = 0;
        Shuffle(r.order, random);
        if (r.mode() == last) std::swap(r.order[0], r.order[1]);
    }
    r.active = true;
    r.start = now;
    r.locked = -1;
    r.offset = static_cast<int>(random(7));
    r.direction = random(2) ? 1 : -1;
    switch (r.mode()) {
    case Laser::Grid:
        r.period = 1230 - 100 * level - (angry ? 90 : 0);
        r.count = level >= 3 || angry ? 2 : 1;
        r.duration = r.count * r.period;
        break;
    case Laser::Crush:
    case Laser::Hunt:
        r.period = 870 - 70 * level - (angry ? 45 : 0);
        r.radius = (r.mode() == Laser::Crush ? 21.f : 29.f) + 3.5f * level + (angry ? 5 : 0);
        r.count = (r.mode() == Laser::Hunt ? 3 : 2) + level / 2;
        r.duration = r.count * r.period + (r.mode() == Laser::Crush ? kCrushClose + kCrushOpen : 0);
        break;
    case Laser::Sweep:
        r.period = 840 - 80 * level - (angry ? 45 : 0);
        r.count = 2 + level / 2 + (angry ? 1 : 0);
        if (r.count > 4) r.count = 4;
        r.duration = (r.count - 1) * r.period + 1440;
        break;
    case Laser::Corridor:
        r.period = 1730 - 105 * level - (angry ? 80 : 0);
        r.count = (level >= 3 || angry) ? 2 : 1;
        r.scissorRadius = 17.f + 2.5f * level + (angry ? 3.f : 0.f);
        r.duration = kScissorWarn + r.count * r.period + r.period / 2 + kCorridorRamp / 2;
        break;
    case Laser::Scissor:
        // Cross the deck, leaving a permanent shelter at either end.
        r.period = 1520 - 110 * level - (angry ? 90 : 0);
        r.count = (level >= 3 || angry) ? 2 : 1;
        r.scissorRadius = 17.f + 2.5f * level + (angry ? 3.f : 0.f);
        r.duration = kScissorWarn + r.count * r.period;
        break;
    }
    r.next = now + r.duration + (angry ? 850 : 1100) - 135 * level;
}

// Render exactly the same lanes, wall edges, passage centres and locks we collide with.
template<class Random>
bool Lasers(Raster& r, unsigned now, int level, bool angry, float ship, Random& random)
{
    if (now >= r.next) StartLaser(r, now, level, angry, random);
    level = LaserLevel(level);
    r.edges = r.ray = r.tracking = r.fired = r.flash = false;
    r.scissor = r.scissorHot = false;
    r.wall = 0;
    r.bands = {};
    const unsigned age = now - r.start;
    if (age >= r.duration) r.active = false;
    if (!r.active) return false;
    if (r.mode() == Laser::Grid) {
        const int n = static_cast<int>(age / r.period);
        if (r.locked != n) {
            if (n) r.offset = (r.offset + 7 + r.direction * (level >= 3 ? 2 : 1)) % 7;
            r.locked = n;
        }
        r.flash = age % r.period >= r.period - kGridFlash;
        return r.flash && !r.gap(static_cast<int>(ship / kLane));
    }
    if (r.mode() == Laser::Sweep) {
        bool hit = false;
        for (int i = 0; i < r.count; ++i) {
            if (age < i * r.period) break;
            const float t = (age - i * r.period) / 1320.f;
            if (t > 1.06f) continue;
            // A triangular path bounds the distance between consecutive openings.
            const int lane = 3 - std::abs((r.offset + i) % 6 - 3);
            const float x = kWidth / 2 + (lane - 1.5f) * r.direction * 182;
            const float y = 100 + (kDeck - 100) * t;
            // Tightened gap for fullscreen balance.
            const float gap = 86.f - 9.f * level - (angry ? 6.f : 0.f);
            r.bands[i] = {x, y, gap};
            hit |= std::fabs(y - kDeck) <= 15 && std::fabs(x - ship) > gap;
        }
        return hit;
    }
    if (r.mode() == Laser::Scissor || r.mode() == Laser::Corridor) {
        r.scissor = true;
        r.scissorHot = age >= kScissorWarn;
        const float clock = r.scissorHot ? float(age - kScissorWarn) : 0.f;
        if (r.mode() == Laser::Corridor) {
            // Ease into the first turn so the player can read the direction.
            // Width and centre vary at different rates, leaving at least 156 clear units even on Very Hard.
            const float travel = clock < kCorridorRamp ? clock * clock / (2 * kCorridorRamp)
                                                       : clock - kCorridorRamp / 2;
            const float phase = 3.14159265f * travel / r.period;
            const float half = r.scissorRadius + (102.f - 6.f * level) + 46.f * (1 + std::cos(3 * phase));
            const float centre = kWidth / 2 + r.direction * (kWidth / 2 - kMargin - half) * std::sin(phase);
            r.scissorA = centre - half;
            r.scissorB = centre + half;
        } else {
            const float edge = kMargin + kEdgeRoom + r.scissorRadius;
            const float progress = 1 - std::fabs(1 - clock / r.period);
            r.scissorA = edge + (kWidth - 2 * edge) * progress;
            r.scissorB = kWidth - r.scissorA;
        }
        return r.scissorHot && (std::fabs(ship - r.scissorA) <= r.scissorRadius ||
                                std::fabs(ship - r.scissorB) <= r.scissorRadius);
    }
    const bool crush = r.mode() == Laser::Crush;
    bool hit = false;
    if (crush) {
        if (age < kCrushWarn) {
            r.edges = true;
            return false;
        }
        const float f = (std::min)({1.f, (age - kCrushWarn) / 950.f, (r.duration - age) / 490.f});
        r.wall = kColumn * f;
        hit = ship < r.wall || ship > kWidth - r.wall;
        if (age < kCrushClose || age >= r.duration - kCrushOpen) return hit;
    }
    r.ray = true;
    const unsigned clock = age - (crush ? kCrushClose : 0);
    const int n = static_cast<int>(clock / r.period);
    const unsigned part = clock % r.period;
    r.tracking = part < 165;
    if (r.tracking || r.locked != n) r.aim = ship;
    r.locked = n;
    r.fired = part >= r.period - kRayFlash;
    return hit || (r.fired && std::fabs(ship - r.aim) <= r.radius);
}

// Detect contact in the simulation so a flash emits only once, even with 8 ms substeps.
template<class Random>
bool UpdateRaster(Raster& r, unsigned now, int level, bool angry, float ship, float previousShip,
                  arcade::Sparks<22>& sparks, unsigned tick, Random& random, arcade::Feedback& fx)
{
    const bool grid = r.flash, ray = r.fired, scHot = r.scissorHot;
    const bool tracking = r.tracking, closing = r.edges;
    const auto bands = r.bands;
    const float oldA = r.scissorA, oldB = r.scissorB;
    bool hit = Lasers(r, now, level, angry, ship, random);
    // Compare relative positions, so even an uncapped flick cannot jump through a live ray.
    const auto crossed = [&](float before, float after) {
        const float a = previousShip - before, b = ship - after;
        return (std::min)(a, b) <= r.scissorRadius && (std::max)(a, b) >= -r.scissorRadius;
    };
    if (scHot && r.scissorHot) hit |= crossed(oldA, r.scissorA) || crossed(oldB, r.scissorB);
    if (ray && r.fired)
        hit |= (std::min)(previousShip, ship) <= r.aim + r.radius && (std::max)(previousShip, ship) >= r.aim - r.radius;
    if (grid && r.flash) {
        const int first = int((std::min)(previousShip, ship) / kLane);
        const int last = int((std::max)(previousShip, ship) / kLane);
        for (int lane = first; lane <= last; ++lane) hit |= !r.gap(lane);
    }
    const auto impact = [&](float x, int count) {
        arcade::Burst(sparks, tick, x, kDeck + 12, count, -1.57f, 1.22f, 240, false, random, "01*/\\|");
    };
    if (r.active && r.start == now) fx.Sound(sfx::scan);
    if (r.ray && tracking && !r.tracking) fx.Sound(sfx::lock);
    if (closing && !r.edges && r.wall > 0) fx.Sound(sfx::crush);
    if (r.scissorHot && !scHot) {
        fx.Sound(sfx::beam);
        fx.shake.Kick(tick, 0, 2.5f, 120);
        impact(r.scissorA, 6);
        impact(r.scissorB, 6);
    }
    if (r.fired && !ray) {
        fx.Sound(sfx::beam);
        impact(r.aim, 9);
    }
    if (r.flash && !grid) {
        fx.Sound(sfx::beam);
        fx.shake.Kick(tick, 0, 3, 125);
        for (int i = 0; i < 7; ++i) if (!r.gap(i)) impact((i + 0.5f) * kLane, 4);
    }
    for (std::size_t i = 0; i < bands.size(); ++i) {
        const auto& band = r.bands[i];
        if (bands[i].y < kDeck && band.y >= kDeck) {
            fx.Sound(sfx::sweep);
            impact(band.x - band.halfGap, 4);
            impact(band.x + band.halfGap, 4);
        }
    }
    return hit;
}

} // namespace sector
