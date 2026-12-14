#pragma once

#include "SectorRaster.h"

// Sector Zero. Hold the lower lane, collect drops and beat the boss.
// All simulation positions are in a 920 x 630 design space. Scale only at the UI boundary.
namespace sector {

struct Skill {
    unsigned interval;
    float speed;
    float drift;
    int hull;
    int fan;
};
constexpr std::array<Skill, 5> kSkills{{
    {1120, 225, 0.85f, 24, 1},
    { 960, 255, 1.00f, 28, 3},
    { 820, 285, 1.15f, 32, 3},
    { 700, 315, 1.30f, 36, 5},
    { 600, 350, 1.45f, 42, 5}
}};

enum class Boss { Sentry, Hive, Coil, Raster, Glitch, Arachnid };
constexpr int kBossCount = 6;
using BossWeights = std::array<int, kBossCount>;
constexpr BossWeights kBossWeights{1, 1, 1, 1, 1, 1};

template <class Random>
Boss PickBoss(int forced, const BossWeights& weights, Random&& random)
{
    if (forced >= 1 && forced <= kBossCount) return static_cast<Boss>(forced - 1);
    int total = 0;
    for (int w : weights) if (w > 0) total += w;
    if (total <= 0) return static_cast<Boss>(random(kBossCount));
    int roll = static_cast<int>(random(static_cast<std::size_t>(total)));
    for (int i = 0; i < kBossCount; ++i) {
        if (weights[i] <= 0) continue;
        if (roll < weights[i]) return static_cast<Boss>(i);
        roll -= weights[i];
    }
    return Boss::Sentry;
}

template <class Random>
Boss PickBoss(int forced, Random&& random)
{
    return PickBoss(forced, kBossWeights, random);
}

enum class BurstMode { Pulse, Fan, Fracture, Desync };
constexpr float kGuardY = 384, kGuardHalf = 52;
constexpr int GuardHealth(int level) { return level == 0 ? 7 : 9; }
constexpr unsigned kBombBlast = 170;

struct Sniper {
    unsigned start = 0, fire = 0;
    float aim = 0, radius = 0;
    bool tracking = false, fired = false;
    bool active() const { return tracking || fire != 0; }
};

struct Bomb {
    unsigned start = 0, impact = 0;
    float originX = 0, originY = 0, target = 0, radius = 0;
    bool burst = false;
    float progress(unsigned now) const {
        return (std::min)(1.f, float(now - start) / (impact - start));
    }
};

struct Glitch {
    int hp[2]{}, hpMax = 0;
    unsigned stunnedUntil = 0, mergeAt = 0, mergedAt = 0;
    unsigned stunAt = 0; // when the last ERROR began (only the picture uses it)
    unsigned breakUntil = 0, restAt = 0;
    unsigned volley = 0, attacks = 0;
    int armour = 0;
    Sniper sniper{};
    Bomb bomb{};
    int guard = 0;
    float guardX = kWidth / 2;
    unsigned blockUntil = 0;
    BurstMode mode{};
    float anchor = 0;
    // RAGE phase Desync Clones
    unsigned cloneAt = 0, cloneUntil = 0;
    bool cloneFired = false;
    float cloneOffset = 220;
    bool linked() const { return hp[0] || hp[1]; }
    bool merged() const { return mergedAt != 0; }
    bool stunned(unsigned now) const { return now < stunnedUntil; }
    bool interrupted(unsigned now) const { return now < breakUntil || stunned(now); }
    bool cloning(unsigned now) const { return cloneUntil != 0 && now < cloneUntil; }
    float fold(unsigned now) const {
        if (!merged()) return 0;
        const float age = static_cast<float>((std::max)(now, breakUntil) - mergedAt);
        const float t = std::clamp((std::min)(age / 480.f, (2680 - age) / 440.f), 0.f, 1.f);
        return t * t * (3 - 2 * t);
    }
};

struct Firewall {
    bool alive = false;
    unsigned born = 0;
    float side = 0;
    float x = 0, y = 0, originX = 0, originY = 0, lock = 0;
    bool locked = false, fired = false;
};

struct HexPod {
    bool alive = false;
    float x = 0, y = 0, targetY = 0;
    unsigned burstAt = 0;
    // Leaves its bay and slides out to targetX while it drops.
    float originX = 0, targetX = 0;
    unsigned born = 0;
};

struct Hornet {
    bool alive = false;
    float x = 0, y = 0, originX = 0, originY = 0, holdX = 0, holdY = 0, targetX = 0;
    unsigned born = 0, diveAt = 0;
    bool diving = false;
};

struct Relay {
    bool alive = false;
    float x = 0, y = 0, originX = 0, originY = 0, targetX = 0, targetY = 0;
    unsigned born = 0, fireAt = 0;
    bool fired = false;
};

struct Orbiter {
    bool alive = false;
    float angle = 0, x = 0, y = 0;
    bool diving = false;
    float dx = 0, dy = 0;
    unsigned born = 0; // the ring opens out of the bays
};

struct HiveState {
    int cycle = 0;
    int addKills = 0;
    int dropCycle = -1;
    std::array<HexPod, 4> pods{};
    std::array<Hornet, 6> hornets{};
    std::array<Relay, 3> relays{};
    std::array<Orbiter, 5> orbiters{};
    unsigned nextPeel = 0;
};

// HIVE's comb: six bays round the eye, bay k at k * 60 degrees (0 points right, y down).
// A launch empties the lower bays first; drones leave from the bay centres.
constexpr float kHiveCell = 16.f, kHiveBay = 27.71f; // cell radius, centre to bay centre
constexpr int kHiveBayOrder[6] = {1, 2, 0, 3, 5, 4};
inline float HiveBayX(int bay) { return kHiveBay * std::cos(bay * 1.047198f); }
inline float HiveBayY(int bay) { return kHiveBay * std::sin(bay * 1.047198f); }

enum class SentryMove { PrismCross, Ricochet, Mortar, Shield };

constexpr float kMortarRadius = 48.f;

struct MortarShell {
    bool alive = false;
    int hp = 0, maxHp = 0;
    float x = 0, y = 0, vy = 0;
    unsigned warnAt = 0, burstAt = 0, flashUntil = 0;
    bool exploded = false;
};

struct RicochetGuide {
    bool on = false;
    float fromX = 0, fromY = 0, wallX = 0, wallY = 0, targetX = 0;
    unsigned fireAt = 0, endAt = 0;
    bool fired = false;
    float speed = 0;
};

struct SentryState {
    SentryMove move = SentryMove::PrismCross;
    int cycle = 0;
    bool active = false;
    bool braced = false;
    float anchorX = kWidth / 2;
    unsigned braceAt = 0;
    unsigned moveAt = 0;   // when the current special began (art only)
    unsigned stunUntil = 0;
    unsigned lastShot = 0; // last turret round (art only)
    // Tracking turret between specials
    float turretAim = kWidth / 2;
    int burstLeft = 0;
    unsigned nextBurst = 0;
    unsigned nextShot = 0;
    // Prism Cross
    int crossLeft = 0;
    unsigned nextCross = 0;
    // Ricochet Volley & Shield light pressure
    int ricochetLeft = 0;
    unsigned nextRicochet = 0;
    std::array<RicochetGuide, 6> guides{};
    // Interceptable Mortar
    std::array<MortarShell, 4> shells{};
    // Stagger Shield
    int shieldHp = 0, shieldMax = 0;
    unsigned shieldFlashUntil = 0;
    unsigned beamStart = 0, beamFireAt = 0, beamEndAt = 0;
    bool beamFired = false;
    float beamRadius = 115.f;
    bool stunned(unsigned elapsed) const { return stunUntil && elapsed < stunUntil; }
    float shieldBeamRadius() const {
        if (shieldMax <= 0) return beamRadius;
        return beamRadius * (0.35f + 0.65f * static_cast<float>(shieldHp) / static_cast<float>(shieldMax));
    }
};

// SENTRY's two side cannons hang from shoulders under the hood wings and swing out toward
// their shot. Lasers and bank shots leave the muzzle; the art draws the barrel from these.
constexpr float kSentryShoulderX = 46, kSentryShoulderY = -16, kSentryBarrel = 34;
constexpr float kSentryRestAim = 0.42f; // radians out from straight down

struct Muzzle { float x, y; };

inline Muzzle SentryMuzzle(float x, float y, float side, float toX, float toY)
{
    const float px = x + side * kSentryShoulderX, py = y + kSentryShoulderY;
    const float a = std::clamp(std::atan2(side * (toX - px), toY - py), 0.25f, 1.1f);
    return {px + side * std::sin(a) * kSentryBarrel, py + std::cos(a) * kSentryBarrel};
}

enum class CoilMove { Slam, Clap, DoubleHammer, Haymaker };

struct CoilState {
    CoilMove move = CoilMove::Slam;
    int cycle = 0;
    int punchesLeft = 0;
    int poise = 0, poiseMax = 0;
    unsigned staggerUntil = 0;
    unsigned moveEnd = 0;
    float anchorX = kWidth / 2;
    unsigned clapMask = 0;
    int clapCount = 0;
    int clapLastFlash = -1;
    bool clapAngry = false;
    float hammerOffset = 0;
    float sweepDir = 1.f;
    unsigned lastSweepSpark = 0;
    bool staggered(unsigned elapsed) const { return staggerUntil && elapsed < staggerUntil; }
};

// The boss path pauses while SENTRY or COIL holds a spot, and the boss always glides from
// where it is drawn now, so no move, stun or stagger can make it jump.
struct BossGlide {
    unsigned wave = ~0u, seen = 0, held = 0, at = 0;
    int mode = -1;
    float key = 0, fromX = 0, fromY = 0, x = 0, y = 0;
};

struct Shockwave {
    bool on = false;
    float x = 0, dx = 0;
    unsigned endAt = 0;
};

struct BeamStrike {
    bool on = false;
    float fromX = 0, fromY = 0, toX = 0;
    float viaX = 0, viaY = 0;
    float radius = 16;
    unsigned start = 0, fireAt = 0, endAt = 0;
    bool fired = false;
    // The ship firing it (an enemy slot): the beam leaves its muzzle wherever the ship has
    // moved since, and stops when the ship is destroyed. -1 keeps the start fixed.
    int owner = -1;
    float offX = 0, offY = 0;
};

struct Cocoon {
    bool alive = false;
    int hp = 0, maxHp = 0;
    float x = 0, y = 0, targetY = 0;
    unsigned hatchAt = 0;
};

struct Spiderling {
    bool alive = false;
    float x = 0, y = 0, dx = 0;
    unsigned burstAt = 0;
    bool landed = false;
};

struct WebZone {
    bool on = false;
    float x = 0, halfW = 0;
    unsigned endAt = 0;
};

struct LegSlam {
    bool on = false;
    float x = 0;
    unsigned warnAt = 0, hitAt = 0, endAt = 0;
    bool struck = false;
    int leg = 0;
};

struct Arachnid {
    int cycle = 0;
    std::array<Cocoon, 4> cocoons{};
    std::array<Spiderling, 4> spiderlings{};
    std::array<WebZone, 2> webs{};
    std::array<LegSlam, 5> slams{};
    unsigned barrageUntil = 0, nextBarrage = 0;
    int barrageStep = 0;
    unsigned webStart = 0, guideAt = 0, clearAt = 0;
    float gapBase = 0;
};

struct Shot {
    bool on = false;
    float x = 0, y = 0, dx = 0, dy = 0;
    bool reflected = false;
    bool fracture = false;
    bool bouncer = false;
    bool homing = false;
    bool swirl = false;
    float swirlPhase = 0;
};
struct Drop {
    bool on = false, repair = false;
    float x = 0, y = 0;
};

constexpr float kShipSpeed = 2100.f;      // Fixed balance speed in arena units/second (mouse & pad).
constexpr float kMaxMouseLead = 260.f;    // Maximum virtual target lead ahead of the ship.
constexpr float kMinMouseRate = 28.f;     // Smooth low-jitter follow rate at rest (/s).
constexpr float kMaxMouseRate = 60.f;     // High-responsiveness follow rate on fast dodges (/s).
constexpr float kReversalSnap = 2.0f;     // Opposite delta (arena units) that cancels old lead immediately.

struct Game {
    arcade::Feedback feedback;
    Skill skill{};
    Boss boss = Boss::Sentry;
    int level = 0;
    Waves waves{};
    Raster raster{};
    Glitch glitch{};
    HiveState hive{};
    Arachnid spider{};
    SentryState sentry{};
    Mine mine{};
    float velocity = 0;
    std::array<Firewall, 2> walls{};
    std::array<Shockwave, 2> shocks{};
    std::array<BeamStrike, 6> beams{};
    unsigned nextSpecial = 0, specialAt = 0;
    float fistX = 0, hand = 1;
    bool fistSpent = false;
    CoilState coil{};
    BossGlide glide{};
    unsigned now = 0, start = 0, waveAt = 0, overAt = 0;
    unsigned nextShot = 600, nextAttack = 1550, safeUntil = 0, boostUntil = 0;
    unsigned flashUntil = 0, warningAt = 0;
    float ship = kWidth / 2, previousShip = kWidth / 2, lock = 0;
    float mouseLead = 0; // Leashed virtual target offset (target - ship); cancelled on reversal.
    bool Crosses(float x, float radius) const {
        return (std::min)(previousShip, ship) <= x + radius && (std::max)(previousShip, ship) >= x - radius;
    }
    int wave = 0, kills = 0, shields = kShields, winner = 0;
    int hull = 0, maxHull = 0, attacker = -1, salvo = 0, spread = 0;
    std::array<Drone, kWaveSlots> enemies{};
    std::array<Shot, 10> shots{};
    std::array<Shot, 48> hostile{};
    Drop drop;
    arcade::Sparks<22> sparks;
};

struct Events {
    bool hit = false, pickup = false, destroyed = false, boss = false, over = false;
};

inline void Formation(Game& g, unsigned elapsed)
{
    const float t = static_cast<float>(elapsed - g.waveAt) * 0.001f;
    const float entry = (std::max)(0.f, 1.f - t * 2.f);
    if (g.wave == 3) {
        const float phase = t * g.skill.drift;
        auto& core = g.enemies[0];
        core.x = kWidth / 2 + 276 * std::sin(phase);
        core.y = 170 + 38 * std::sin(phase * 2) - 54 * entry;
        if (g.boss == Boss::Sentry || g.boss == Boss::Coil) {
            const bool sentry = g.boss == Boss::Sentry;
            const auto& st = g.sentry;
            const auto& c = g.coil;
            // 0 patrol, 1 holds the anchor for a move, 2 stunned or staggered where it was hit.
            int mode = 0;
            float key = 0;
            if (sentry ? st.stunned(elapsed) : c.staggered(elapsed)) mode = 2, key = sentry ? st.anchorX : c.anchorX;
            else if (sentry ? st.braced : (g.specialAt && c.moveEnd && elapsed < c.moveEnd)) mode = 1, key = sentry ? st.anchorX : c.anchorX;
            auto& gl = g.glide;
            const bool fresh = gl.wave != g.waveAt;
            if (fresh) gl = {g.waveAt, elapsed, 0, elapsed, mode, key};
            else if (gl.mode != 0) gl.held += elapsed - gl.seen;
            gl.seen = elapsed;
            const float p = static_cast<float>(elapsed - g.waveAt - gl.held) * 0.001f * g.skill.drift;
            const float baseX = sentry ? kWidth / 2 + 250 * std::sin(p * 0.92f) : kWidth / 2 + 240 * std::sin(p * 0.9f);
            const float baseY = sentry ? 162 + 26 * std::sin(p * 2.f) - 48 * entry : 172 + 22 * std::sin(p * 3.2f) - 44 * entry;
            const float hover = 3.f * std::sin(t * 4.6f);
            float tx = baseX, ty = baseY;
            if (mode == 1) tx = key, ty = baseY + hover;
            if (mode == 2) tx = key, ty = baseY + (sentry ? 18.f : 26.f);
            if (fresh) gl.x = gl.fromX = tx, gl.y = gl.fromY = ty;
            if (mode != gl.mode || key != gl.key) {
                gl.fromX = gl.x;
                gl.fromY = gl.y;
                gl.at = elapsed;
                gl.mode = mode;
                gl.key = key;
            }
            const unsigned ms = mode == 2 ? 220u : mode == 1 ? (sentry ? 300u : 340u) : 380u;
            const float u = elapsed - gl.at >= ms ? 1.f : static_cast<float>(elapsed - gl.at) / ms;
            const float sm = u * u * (3 - 2 * u);
            gl.x = gl.fromX + (tx - gl.fromX) * sm;
            gl.y = gl.fromY + (ty - gl.fromY) * sm;
            core.x = gl.x;
            core.y = gl.y;
        }
        if (g.boss == Boss::Hive) {
            core.x = kWidth / 2 + 242 * std::sin(phase * 0.86f);
            core.y = 150 + 21 * std::sin(phase * 3) - 40 * entry;
        }
        if (g.boss == Boss::Raster) {
            core.x = kWidth / 2 + 312 * std::sin(phase * (0.85f + 0.09f * (std::max)(0, g.level - 1)));
            core.y = 122 - 42 * entry;
        }
        if (g.boss == Boss::Arachnid) {
            core.x = kWidth / 2 + 250 * std::sin(phase * 0.95f);
            core.y = 154 + 26 * std::sin(phase * 2.4f) - 46 * entry;
        }
        if (g.boss == Boss::Glitch) {
            const auto& z = g.glitch;
            const float fold = z.fold(elapsed);
            const float sway = z.linked() ? 152 * std::sin(phase * 1.3f) : 254 * std::sin(phase * 1.65f);
            core.x = kWidth / 2 + (1 - fold) * sway;
            if (z.stunnedUntil && elapsed < z.stunnedUntil + 420) {
                const float tMove = z.stunned(elapsed) ? 0.f : (elapsed - z.stunnedUntil) / 420.f;
                core.x = z.anchor + (core.x - z.anchor) * tMove;
            }
            core.y = 152 - 42 * entry;
            for (int j = 0; j < 2; ++j) {
                auto& copy = g.enemies[j + 1];
                const float sign = j ? 1.f : -1.f;
                copy.x = core.x + sign * (224 - 118 * fold); // shards meet the core along the crack
                copy.y = core.y + (1 - fold) * (74 + sign * 44 * std::sin(phase * 2));
            }
        }
        return;
    }
    const auto& plan = g.waves[g.wave];
    for (auto& d : g.enemies) {
        Place(plan, d.lane, t, g.skill.drift, d.x, d.y);
        if (d.destination >= 0) Place(plan, d.destination, t, g.skill.drift, d.echoX, d.echoY);
        if (d.diveAt && elapsed - d.diveAt < 860) {
            const float plunge = std::sin((elapsed - d.diveAt) * (3.141593f / 860));
            d.y += (440 - d.y) * plunge * plunge;
        }
    }
}

inline bool Finished(const Game& g) { return g.winner && g.now - g.overAt >= kEndMs; }

template <std::size_t N>
bool Fire(std::array<Shot, N>& pool, float x, float y, float dx, float dy,
          bool reflected = false, bool fracture = false,
          bool bouncer = false, bool homing = false, bool swirl = false, float swirlPhase = 0)
{
    for (auto& s : pool) {
        if (s.on) continue;
        s = {true, x, y, dx, dy, reflected, fracture, bouncer, homing, swirl, swirlPhase};
        return true;
    }
    return false;
}

inline bool AddBeam(Game& g, float fromX, float fromY, float toX, float radius,
                    unsigned start, unsigned warnMs, unsigned durationMs,
                    float viaX = 0, float viaY = 0, int owner = -1)
{
    for (auto& b : g.beams) {
        if (b.on) continue;
        b = {true, fromX, fromY, std::clamp(toX, kMargin, kWidth - kMargin),
             viaX, viaY, radius, start, start + warnMs, start + warnMs + durationMs, false};
        if (owner >= 0) {
            b.owner = owner;
            b.offX = fromX - g.enemies[owner].x;
            b.offY = fromY - g.enemies[owner].y;
        }
        return true;
    }
    return false;
}

// A bank shot aims at the target's mirror image behind the nearer side wall: it meets the
// wall at wallY and bounces onto the target.
constexpr float kBounceWall = 12;
struct Bank { float wallX = 0, wallY = 0, mirror = 0; };
inline Bank BankShot(float x, float y, float target)
{
    const float wallX = x < kWidth / 2 ? kBounceWall : kWidth - kBounceWall;
    const float mirror = 2 * wallX - target;
    return {wallX, y + (kDeck - y) * (wallX - x) / (mirror - x), mirror};
}

// Boss clocks use elapsed round time. The renderer reads the same phases as collisions.
struct Fist {
    float extension = 0;
    float lift = 0;
    bool aiming = false, down = false;
};
inline float Smooth(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

constexpr unsigned kFistDrop = 240, kFistBack = 280;
inline unsigned FistWindup(int level) { return 600 - 45 * level; }
inline unsigned FistHold(int level) { return 460 + 25 * level; }
inline unsigned FistRelease(int level) { return FistWindup(level) + kFistDrop + FistHold(level); }
inline Fist Punch(const Game& g, unsigned elapsed)
{
    if (g.boss != Boss::Coil || !g.specialAt || g.coil.move != CoilMove::Slam || g.coil.staggered(elapsed)) return {};
    const unsigned age = elapsed - g.specialAt;
    const unsigned windup = FistWindup(g.level);
    const unsigned release = FistRelease(g.level);
    if (age < windup) return {0, Smooth(static_cast<float>(age) / windup), true, false};
    if (age < windup + kFistDrop) {
        const float t = (age - windup) / static_cast<float>(kFistDrop);
        return {t * t, 1.f, true, false};
    }
    if (age < release) return {1, 0.f, false, true};
    if (age < release + kFistBack) return {1.f - Smooth(static_cast<float>(age - release) / kFistBack), 0.f, false, false};
    return {};
}

// THUNDER CLAP: 3..5 rhythmic claps. Palm Clap (inward) strikes between hands;
// Backhand Clap (outward) strikes outside hands, leaving a safe punish pocket under COIL.
constexpr unsigned kClapFlash = 200;
inline int ClapCount(int level) { return 3 + (level + 1) / 2; }
inline unsigned ClapWarn(int level, bool angry) { return 560 - 45 * level - (angry ? 30 : 0); }
inline unsigned ClapGap(int level) { return 200 - 20 * level; }
inline unsigned ClapStep(int level, bool angry) { return ClapWarn(level, angry) + kClapFlash + ClapGap(level); }
inline float ClapHalfSpan(int level) { return 165.f - 6.f * level; }
struct ClapState {
    bool active = false, warn = false, hot = false, inward = true;
    int index = 0, count = 0;
    float center = kWidth / 2, halfSpan = 160.f, progress = 0;
};
inline ClapState CoilClap(const Game& g, unsigned elapsed)
{
    if (g.boss != Boss::Coil || !g.specialAt || g.coil.move != CoilMove::Clap || g.coil.staggered(elapsed)) return {};
    const unsigned warn = ClapWarn(g.level, g.coil.clapAngry);
    const unsigned step = ClapStep(g.level, g.coil.clapAngry);
    const int count = g.coil.clapCount > 0 ? g.coil.clapCount : ClapCount(g.level);
    const unsigned age = elapsed - g.specialAt;
    if (age >= static_cast<unsigned>(count) * step) return {};
    const int idx = static_cast<int>(age / step);
    const unsigned part = age % step;
    const bool inward = ((g.coil.clapMask >> idx) & 1u) != 0;
    ClapState c{true, part < warn, part >= warn && part < warn + kClapFlash, inward,
                idx, count, g.coil.anchorX, ClapHalfSpan(g.level), 0.f};
    if (c.warn) c.progress = static_cast<float>(part) / warn;
    else if (c.hot) c.progress = static_cast<float>(part - warn) / kClapFlash;
    else c.progress = static_cast<float>(part - warn - kClapFlash) / ClapGap(g.level);
    return c;
}

// DOUBLE HAMMER: both fists slam symmetrically around a safe "courage corridor" under COIL.
constexpr unsigned kHammerDrop = 220, kHammerBack = 300;
inline unsigned HammerWarn(int level) { return 620 - 45 * level; }
inline unsigned HammerHold(int level) { return 620 + 20 * level; }
inline unsigned HammerRelease(int level) { return HammerWarn(level) + kHammerDrop + HammerHold(level); }
struct HammerState {
    bool active = false, aiming = false, down = false;
    float extension = 0, lift = 0, corridorX = kWidth / 2, gapHalf = 70.f, leftX = 0, rightX = 0;
};
inline HammerState CoilHammer(const Game& g, unsigned elapsed)
{
    if (g.boss != Boss::Coil || !g.specialAt || g.coil.move != CoilMove::DoubleHammer || g.coil.staggered(elapsed)) return {};
    const unsigned age = elapsed - g.specialAt;
    const unsigned warn = HammerWarn(g.level);
    const unsigned release = HammerRelease(g.level);
    if (age >= release + kHammerBack) return {};
    const float gapHalf = 74.f - 4.f * g.level;
    const float cx = std::clamp(g.coil.anchorX + g.coil.hammerOffset, 180.f, kWidth - 180.f);
    HammerState h{true, false, false, 0.f, 0.f, cx, gapHalf, cx - gapHalf - 42.f, cx + gapHalf + 42.f};
    if (age < warn) {
        h.aiming = true;
        h.extension = 0.f;
        h.lift = Smooth(static_cast<float>(age) / warn);
    } else if (age < warn + kHammerDrop) {
        h.aiming = true;
        const float t = static_cast<float>(age - warn) / kHammerDrop;
        h.extension = t * t;
        h.lift = 1.f;
    } else if (age < release) {
        h.down = true;
        h.extension = 1.f;
    } else {
        h.extension = 1.f - Smooth(static_cast<float>(age - release) / kHammerBack);
    }
    return h;
}

// SWEEPING HAYMAKER: one fist drops to an edge and drags 64% across the deck while COIL
// leans into the opposite safe third.
constexpr unsigned kHaymakerBack = 380;
inline unsigned HaymakerWarn(int level) { return 620 - 45 * level; }
inline unsigned HaymakerSweep(int level) { return 760 - 55 * level; }
struct HaymakerState {
    bool active = false, aiming = false, sweeping = false;
    float fistX = 0, startX = 0, endX = 0, safeCenter = kWidth / 2, extension = 0;
};
inline HaymakerState CoilHaymaker(const Game& g, unsigned elapsed)
{
    if (g.boss != Boss::Coil || !g.specialAt || g.coil.move != CoilMove::Haymaker || g.coil.staggered(elapsed)) return {};
    const unsigned age = elapsed - g.specialAt;
    const unsigned warn = HaymakerWarn(g.level);
    const unsigned sweep = HaymakerSweep(g.level);
    if (age >= warn + sweep + kHaymakerBack) return {};
    const float dir = g.coil.sweepDir >= 0 ? 1.f : -1.f;
    const float startX = dir > 0 ? kMargin + 22.f : kWidth - kMargin - 22.f;
    const float endX = startX + dir * (kWidth - 2.f * kMargin) * 0.64f;
    const float safeCenter = dir > 0 ? kWidth - 170.f : 170.f;
    HaymakerState hm{true, false, false, startX, startX, endX, safeCenter, 1.f};
    if (age < warn) {
        hm.aiming = true;
        hm.extension = Smooth(static_cast<float>(age) / (warn * 0.85f));
    } else if (age < warn + sweep) {
        hm.sweeping = true;
        const float u = Smooth(static_cast<float>(age - warn) / sweep);
        hm.fistX = startX + (endX - startX) * u;
        hm.extension = 1.f;
    } else {
        hm.fistX = endX;
        hm.extension = 1.f - Smooth(static_cast<float>(age - warn - sweep) / kHaymakerBack);
    }
    return hm;
}

inline bool CoilWindupActive(const Game& g, unsigned elapsed)
{
    if (g.boss != Boss::Coil || !g.specialAt || g.coil.staggered(elapsed)) return false;
    switch (g.coil.move) {
    case CoilMove::Slam: return Punch(g, elapsed).aiming;
    case CoilMove::Clap: return CoilClap(g, elapsed).warn;
    case CoilMove::DoubleHammer: return CoilHammer(g, elapsed).aiming;
    case CoilMove::Haymaker: return CoilHaymaker(g, elapsed).aiming;
    }
    return false;
}

// When the current COIL special lets go of both hands. The next one waits for it.
constexpr unsigned kCoilRest = 560;
inline unsigned CoilMoveEnd(const Game& g)
{
    if (!g.specialAt) return 0;
    switch (g.coil.move) {
    case CoilMove::Slam:
        return g.specialAt + FistRelease(g.level) + kFistBack;
    case CoilMove::Clap: {
        const int count = g.coil.clapCount > 0 ? g.coil.clapCount : ClapCount(g.level);
        return g.specialAt + static_cast<unsigned>(count) * ClapStep(g.level, g.coil.clapAngry);
    }
    case CoilMove::DoubleHammer:
        return g.specialAt + HammerRelease(g.level) + kHammerBack;
    case CoilMove::Haymaker:
        return g.specialAt + HaymakerWarn(g.level) + HaymakerSweep(g.level) + kHaymakerBack;
    }
    return 0;
}

constexpr float kFistRadius = 42;
constexpr unsigned kWallAim = 620, kWallFire = 1050;

inline void Launch(Game& g, float x, float y, float target, float speed,
                   bool fracture = false, bool bouncer = false, bool homing = false,
                   bool swirl = false, float swirlPhase = 0)
{
    const float denom = (std::max)(20.f, kDeck - y);
    Fire(g.hostile, x, y, (target - x) * speed / denom, speed, false, fracture, bouncer, homing, swirl, swirlPhase);
}

inline bool InWeb(const Game& g, unsigned elapsed, float x)
{
    if (g.wave != 3 || g.boss != Boss::Arachnid) return false;
    for (const auto& w : g.spider.webs) {
        if (w.on && elapsed < w.endAt && std::fabs(x - w.x) <= w.halfW) return true;
    }
    return false;
}

} // namespace sector
