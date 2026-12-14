#pragma once

// Wild Wasteland's "decryption under fire": a bullet-hell dodge over the whole field. The player's
// core <+> glides after the mouse (or the glyph under the gamepad's cursor); the progress bar at
// the top fills in a fixed time. Packets fly in from the edges; specials join as the bar fills:
// lasers that blink a warning line and fire (across, then also at a slant and as crosses), bombs
// that land, tick and burst into rings of shards, missiles that home in for a while and then fly
// straight, and hexagons that fire six rays; on the hardest locks also sweeps (rays that turn
// through the core's spot), missiles that split into a fan and hexagons that fire twice. Three
// shields: a hit shakes the screen and leaves the core untouchable for a moment. Live to 100% and
// the terminal opens. The harder the lock, the longer, faster and denser the fire and the more
// kinds of it.
// Fairness, by construction: every laser and ray warns before it fires; bombs land and hexagons
// stand at least kKeepLines from the core; a bomb's ring leaves gaps wider than the core from
// half that distance out; missiles turn no tighter than their speed allows and stop homing, and
// split only far enough out for the fan's gaps to be wider than the core; a sweep's pivot is far
// off and its warning shows the whole wedge it will burn.
// Pure: the plugin feeds the court's size, the time and the core's target, and draws the Frame.

#include "Arcade.h"
#include "ArcadeFeedback.h"
#include "ArcadeGraphics/Effects.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>

namespace decrypt {

// The art helpers' types, pinned (MSVC would take Gdiplus::Point in the preview tools).
using Point = arcade::gfx::Point;
using Ink = arcade::gfx::Ink;

constexpr float kPi = 3.14159265f;

// The specials, in the order their weights are listed.
enum class Special { Laser, Cross, Bomb, Missile, Hex, Sweep };
constexpr std::size_t kSpecialKinds = 6;
// When each kind may first come, from the start.
constexpr std::array<unsigned, kSpecialKinds> kSpecialFromMs{5500, 13000, 7500, 9500, 11500, 8500};

// The fire by lock level. The bar fills in durationMs. Packets cross the court in crossSeconds
// (the long way for side packets, the short way for top and bottom ones); a new one every spawnMs
// at the start, down to spawnMs * kRampEnd by the end. Volleys are columns of packets with one
// gap. A special every specialMs, picked by weight among the kinds the level has and the time
// allows; lasers warn for warnMs (slanted ones, sweeps and hexagons a little longer).
struct Skill {
    unsigned durationMs;
    float crossSeconds;
    unsigned spawnMs;
    int aimedPercent;     // Packets aimed at the core rather than straight across.
    int volleyPercent;    // Spawns that are volleys, from kVolleyFromMs.
    float gapLines;       // A volley's gap, in field lines.
    unsigned specialMs;
    unsigned warnMs;
    std::array<int, kSpecialKinds> weights;  // Laser, cross, bomb, missile, hexagon, sweep; 0: never.
    int slantPercent;     // Lasers at a slant rather than across.
    int shards;           // A bomb's ring.
    bool secondRing;      // A slower second ring between the first one's shards.
    float missileTurn;    // Radians a second.
    bool splitMissiles;   // Missiles burst into a fan of shards when they stop homing.
    int hexRounds;        // Hexagons fire this many times, each turned half a gap from the last.
};

constexpr std::size_t kLevels = 5;
constexpr std::array<Skill, kLevels> kSkills{{
    {18000, 3.20f, 820, 15, 8, 4.0f, 3000, 750, {4, 0, 3, 0, 0, 0}, 0, 8, false, 1.5f, false, 1},     // Very Easy
    {20000, 2.90f, 720, 22, 11, 3.7f, 2700, 680, {4, 1, 3, 2, 0, 0}, 0, 9, false, 1.7f, false, 1},    // Easy
    {23000, 2.60f, 640, 30, 14, 3.4f, 2450, 620, {3, 1, 3, 2, 2, 0}, 30, 10, false, 1.9f, false, 1},  // Average
    {26000, 2.35f, 570, 38, 17, 3.1f, 2100, 570, {3, 2, 3, 2, 2, 3}, 50, 12, true, 2.2f, false, 1},   // Hard
    {30000, 2.05f, 505, 46, 21, 2.8f, 1750, 510, {3, 2, 3, 3, 3, 3}, 60, 12, true, 2.6f, true, 2},    // Very Hard
}};

constexpr Skill SkillFor(int lockLevel)
{
    return kSkills[static_cast<std::size_t>(std::clamp(lockLevel, 0, static_cast<int>(kLevels) - 1))];
}

constexpr unsigned kCalmEndMs = 1300;     // Nothing new is fired in the last stretch.
constexpr unsigned kVolleyFromMs = 6500;
constexpr float kRampEnd = 0.62f;         // Spawns come this much more often by the end.
constexpr int kShields = 3;
constexpr unsigned kInvulnerableMs = 800;
constexpr unsigned kShakeMs = 300;
constexpr unsigned kFireMs = 260;         // A laser hurts this long...
constexpr unsigned kBeamFadeMs = 180;     // ...then fades harmlessly.
constexpr unsigned kSlantWarnMs = 90;     // Slanted lasers warn this much longer...
constexpr unsigned kHexWarnMs = 220;      // ...hexagons this much...
constexpr unsigned kSweepWarnMs = 400;    // ...sweeps this much.
constexpr float kSweepArc = 1.0f;         // A sweep turns through this many radians...
constexpr unsigned kSweepMs = 1000;       // ...in this long, burning all the way.
constexpr float kSweepKeepLines = 9.0f;   // A sweep's pivot is at least this far from the core...
constexpr float kSweepNearLines = 1.5f;   // ...and it starts this far from the core's spot...
constexpr float kSweepFarLines = 3.5f;    // ...to this far, so one short step gets out behind it.
constexpr unsigned kEndMs = 2600;
constexpr float kKeepLines = 4.5f;        // Bombs land and hexagons stand at least this far from the core.
constexpr unsigned kBombFlightMs = 550;
constexpr unsigned kBombFuseMs = 950;
constexpr float kSecondRingPace = 0.62f;  // The second ring's speed, of the first's.
constexpr unsigned kMissileHomeMs = 1900; // Missiles home this long, then fly straight.
constexpr float kMissilePace = 0.62f;     // Of a packet's pace.
constexpr float kSplitKeepLines = 3.5f;   // A missile only splits this far from the core or farther...
constexpr float kSplitSpread = 0.35f;     // ...into three shards this many radians apart...
constexpr float kSplitPace = 1.25f;       // ...this much faster than it flew.
constexpr unsigned kSplitWarnMs = 350;    // Its head blinks fast this long before.
constexpr float kCoreRate = 38.0f;        // The core closes this share of the gap a second...
constexpr float kCoreTopSpeed = 4.0f;     // ...but no faster than this many court heights a second.
constexpr std::size_t kPackets = 64;      // Packets, shards and missiles.
constexpr std::size_t kLasers = 8;
constexpr std::size_t kBombs = 2;
constexpr std::size_t kHexes = 2;
constexpr std::size_t kTrail = 10;
constexpr std::size_t kSparks = 24;
constexpr unsigned kTrailMs = 200;
constexpr std::string_view kCore = "<+>";

// The court in pixels. line is a field line's height, glyph a field glyph's width. The top line
// is the readout.
struct Court {
    float width = 665.0f;
    float height = 476.0f;
    float line = 28.0f;
    float glyph = 17.5f;

    float Hud() const { return line; }
    float Top() const { return Hud() + 2; }            // The play area, below the readout.
    float Radius() const { return line * 0.22f; }      // The core's hit circle; it looks bigger.
    float Packet() const { return line * 0.7f; }
    float Shard() const { return line * 0.38f; }
    float Missile() const { return line * 0.5f; }      // A missile's hit box.
};

inline Court CourtOf(float width, float height, float lines, float glyph)
{
    Court court;
    court.width = (std::max)(width, 120.0f);
    court.height = (std::max)(height, 80.0f);
    court.line = court.height / (std::max)(lines, 4.0f);
    court.glyph = glyph > 1.0f ? glyph : court.width / 40.0f;
    return court;
}

enum class Kind : unsigned char { Block, Shard, Missile };

struct Packet {
    bool on = false;
    Kind kind = Kind::Block;
    float x = 0;          // Centre.
    float y = 0;
    float width = 0;
    float height = 0;
    float speedX = 0;
    float speedY = 0;
    unsigned born = 0;
    unsigned homeUntil = 0;  // Missiles: steer at the core until then.
    bool splits = false;     // Missiles: burst into a fan of shards then.
};

// A laser's line passes through (x, y) at `angle` across the whole play area; a ray only goes on
// from (x, y). A sweep is a ray that turns `turn` radians a second while it burns.
struct Laser {
    bool on = false;
    float x = 0;
    float y = 0;
    float angle = 0;
    float thick = 0;
    unsigned warnAt = 0;
    unsigned fireAt = 0;  // Warning until here, then fire for fireMs, then fade.
    bool fired = false;
    float turn = 0;
    unsigned fireMs = kFireMs;
    bool ray = false;
    bool hex = false;
};

// A hexagon: its three lasers through its centre fire six rays from its corners.
struct Hex {
    bool on = false;
    float x = 0;
    float y = 0;
    float angle = 0;
    unsigned warnAt = 0;
    unsigned fireAt = 0;
    int rounds = 1;       // Volleys left, this one counted.
};

// A bomb flies from an edge to its spot, ticks and bursts into rings of shards.
struct Bomb {
    bool on = false;
    float fromX = 0;
    float fromY = 0;
    float x = 0;          // Its spot.
    float y = 0;
    float spin = 0;       // The first shard's angle.
    unsigned launchAt = 0;
    unsigned landAt = 0;
    unsigned blowAt = 0;
};

// Six pulses in three accelerating groups. Sound and flash use the same clock.
inline int FuseBeat(const Bomb& bomb, unsigned now)
{
    if (static_cast<int>(now - bomb.landAt) < 0) return -1;
    const unsigned age = now - bomb.landAt;
    const unsigned slow = bomb.blowAt - bomb.landAt - 610;
    if (age < slow) return static_cast<int>(age * 2 / slow);
    if (age < slow + 360) return 2 + static_cast<int>((age - slow) / 90);
    return 6 + static_cast<int>((age - slow - 360) * 6 / 250);
}

struct TrailDot {
    float x = 0;
    float y = 0;
    unsigned at = 0;
    char glyph = 0;       // 0: unused.
};

enum class Event { None, Fire, Hit, Over };

// Only for the picture: a shock ring where a bomb burst, a missile split or the core was hit.
struct Blast {
    bool on = false;
    float x = 0;
    float y = 0;
    float size = 0;
    unsigned at = 0;
};
constexpr std::size_t kBlasts = 4;
constexpr unsigned kBlastMs = 420;

struct Game {
    arcade::Feedback feedback;
    Court court;
    Skill skill = kSkills[2];
    unsigned start = 0;
    unsigned now = 0;
    float coreX = 0;
    float coreY = 0;
    int shields = kShields;
    unsigned hitAt = 0;           // 0 never.
    unsigned safeUntil = 0;
    unsigned nextSpawn = 0;
    unsigned nextSpecial = 0;
    std::array<Packet, kPackets> packets{};
    std::array<Laser, kLasers> lasers{};
    std::array<Hex, kHexes> hexes{};
    std::array<Bomb, kBombs> bombs{};
    std::array<TrailDot, kTrail> trail{};
    std::size_t trailNext = 0;
    arcade::Sparks<kSparks> sparks;
    int winner = 0;               // 1 the player lived, 2 the shields broke.
    unsigned overAt = 0;
    unsigned burstsDone = 0;
    std::array<Blast, kBlasts> blasts{};
    std::size_t blastNext = 0;
};

inline void AddBlast(Game& game, float x, float y, float size)
{
    game.blasts[game.blastNext] = {true, x, y, size, game.now};
    game.blastNext = (game.blastNext + 1) % kBlasts;
}

inline Game Start(unsigned now, Court court, Skill skill)
{
    Game game;
    game.court = court;
    game.skill = skill;
    game.start = game.now = now;
    game.coreX = court.width / 2;
    game.coreY = (court.Top() + court.height) / 2;
    game.nextSpawn = now + 700;
    game.nextSpecial = now + kSpecialFromMs[0];
    return game;
}

inline unsigned Elapsed(const Game& game)
{
    return (std::min)((game.winner ? game.overAt : game.now) - game.start, game.skill.durationMs);
}

inline int Percent(const Game& game)
{
    return static_cast<int>(static_cast<unsigned long long>(Elapsed(game)) * 100 / game.skill.durationMs);
}

inline bool Finished(const Game& game)
{
    return game.winner && game.now - game.overAt >= kEndMs;
}

// How often packets come: from spawnMs at the start to spawnMs * kRampEnd at the end.
inline unsigned SpawnGap(const Game& game)
{
    const float share = static_cast<float>(Elapsed(game)) / static_cast<float>(game.skill.durationMs);
    return static_cast<unsigned>(static_cast<float>(game.skill.spawnMs) * (1.0f - (1.0f - kRampEnd) * share));
}

// A packet's pace across the court.
inline float Pace(const Game& game)
{
    return game.court.width / game.skill.crossSeconds;
}

// A bomb's shards: the first ring's speed, and shard `index`'s angle (the second ring sits
// between the first one's shards).
inline float ShardSpeed(const Game& game)
{
    return (game.court.height - game.court.Top()) / (game.skill.crossSeconds * 0.75f);
}

inline float ShardAngle(const Game& game, const Bomb& bomb, int index, bool second)
{
    const float step = 2 * kPi / static_cast<float>(game.skill.shards);
    return bomb.spin + step * (static_cast<float>(index) + (second ? 0.5f : 0.0f));
}

// Where the bomb is: flying in, then on its spot.
inline void BombAt(const Bomb& bomb, unsigned now, float& x, float& y)
{
    const float share = (std::min)(static_cast<float>(now - bomb.launchAt) / static_cast<float>(kBombFlightMs), 1.0f);
    const float eased = 1.0f - (1.0f - share) * (1.0f - share);
    x = bomb.fromX + (bomb.x - bomb.fromX) * eased;
    y = bomb.fromY + (bomb.y - bomb.fromY) * eased;
}

inline bool Firing(const Laser& laser, unsigned now)
{
    return laser.on && static_cast<int>(now - laser.fireAt) >= 0 && now - laser.fireAt < laser.fireMs;
}

// Where a laser points at `at`: sweeps turn while they burn and stay where they stopped.
inline float AngleAt(const Laser& laser, unsigned at)
{
    if (laser.turn == 0.0f || static_cast<int>(at - laser.fireAt) <= 0) return laser.angle;
    const unsigned burnt = (std::min)(at - laser.fireAt, laser.fireMs);
    return laser.angle + laser.turn * static_cast<float>(burnt) / 1000.0f;
}

// Whether a circle at (x, y) of `radius` is in the laser's fire at `at`.
inline bool Burns(const Laser& laser, unsigned at, float x, float y, float radius)
{
    if (!Firing(laser, at)) return false;
    const float angle = AngleAt(laser, at);
    if (laser.ray && (x - laser.x) * std::cos(angle) + (y - laser.y) * std::sin(angle) < -radius) return false;
    return arcade::LineDistance(x, y, laser.x, laser.y, angle) < laser.thick / 2 + radius;
}

// The part of a laser's line in the play area, as distances along it from (x, y).
inline bool LaserSpan(const Laser& laser, float angle, const Court& court, float& from, float& to)
{
    if (!arcade::ClipLine(laser.x, laser.y, angle, 0.0f, court.Top(), court.width, court.height, from, to)) return false;
    if (laser.ray) from = (std::max)(from, 0.0f);
    return to > from;
}

template <class List>
std::size_t Active(const List& list)
{
    std::size_t count = 0;
    for (const auto& item : list) count += item.on ? 1 : 0;
    return count;
}

inline Packet* FreePacket(Game& game)
{
    for (auto& packet : game.packets) {
        if (!packet.on) return &packet;
    }
    return nullptr;
}

inline Laser* FreeLaser(Game& game)
{
    for (auto& laser : game.lasers) {
        if (!laser.on) return &laser;
    }
    return nullptr;
}

// A spot in the play area `margin` from its edges and at least `keep` from the core (the
// farthest of a few tries when none is that far).
template <class Random>
void FarSpot(const Game& game, float keep, float margin, Random& random, float& x, float& y)
{
    const auto& court = game.court;
    float best = -1.0f;
    for (int attempt = 0; attempt < 16; ++attempt) {
        const float spotX = arcade::Uniform(random, margin, court.width - margin);
        const float spotY = arcade::Uniform(random, court.Top() + margin, court.height - margin);
        const float distance = std::hypot(spotX - game.coreX, spotY - game.coreY);
        if (distance > best) {
            best = distance;
            x = spotX;
            y = spotY;
        }
        if (distance >= keep) return;
    }
}

// A point on a random edge of the play area (just outside it) at least `keep` from the core when
// one is found.
template <class Random>
void EdgeSpot(const Game& game, float keep, Random& random, float& x, float& y)
{
    const auto& court = game.court;
    float best = -1.0f;
    for (int attempt = 0; attempt < 12; ++attempt) {
        const int side = static_cast<int>(random(4));
        float spotX = side == 0 ? -court.line * 0.5f : side == 1 ? court.width + court.line * 0.5f
                                                                 : arcade::Uniform(random, 0.0f, court.width);
        float spotY = side == 2 ? court.Top() - court.line * 0.5f
                      : side == 3 ? court.height + court.line * 0.5f
                                  : arcade::Uniform(random, court.Top(), court.height);
        const float distance = std::hypot(spotX - game.coreX, spotY - game.coreY);
        if (distance > best) {
            best = distance;
            x = spotX;
            y = spotY;
        }
        if (distance >= keep) return;
    }
}

// One packet from a random edge, straight across or aimed at the core; some are long bars.
template <class Random>
void SpawnPacket(Game& game, Random& random)
{
    auto* packet = FreePacket(game);
    if (!packet) return;
    const auto& court = game.court;
    const int roll = static_cast<int>(random(100));
    const int side = roll < 35 ? 0 : roll < 70 ? 1 : roll < 85 ? 2 : 3;  // Left, right, top, bottom.
    const bool across = side < 2;
    const float size = court.Packet() * arcade::Uniform(random, 0.8f, 1.2f);
    float width = size;
    float height = size;
    if (random(4) == 0) (across ? height : width) = court.line * arcade::Uniform(random, 1.5f, 2.6f);
    const float pace = (across ? court.width : court.height - court.Top()) / game.skill.crossSeconds *
                       arcade::Uniform(random, 0.85f, 1.2f);
    float x = 0;
    float y = 0;
    if (across) {
        x = side == 0 ? -width / 2 : court.width + width / 2;
        y = arcade::Uniform(random, court.Top() + height / 2, court.height - height / 2);
    } else {
        x = arcade::Uniform(random, width / 2, court.width - width / 2);
        y = side == 2 ? court.Top() - height / 2 : court.height + height / 2;
    }
    float speedX = side == 0 ? pace : side == 1 ? -pace : 0.0f;
    float speedY = side == 2 ? pace : side == 3 ? -pace : 0.0f;
    if (static_cast<int>(random(100)) < game.skill.aimedPercent) {
        const float toX = game.coreX - x;
        const float toY = game.coreY - y;
        const float length = std::hypot(toX, toY);
        if (length > 1.0f) {
            speedX = toX / length * pace;
            speedY = toY / length * pace;
        }
    }
    *packet = {true, Kind::Block, x, y, width, height, speedX, speedY, game.now, 0};
}

// A column of packets with one gap, from one side.
template <class Random>
void SpawnVolley(Game& game, Random& random)
{
    const auto& court = game.court;
    const bool fromLeft = random(2) == 0;
    const float size = court.Packet();
    const float top = court.Top();
    const float span = court.height - top;
    const float gap = court.line * game.skill.gapLines;
    const float gapAt = arcade::Uniform(random, top + gap / 2, court.height - gap / 2);
    const float pace = court.width / (game.skill.crossSeconds * 1.25f);
    const int count = static_cast<int>(span / (size * 1.25f));
    for (int index = 0; index < count; ++index) {
        const float y = top + (static_cast<float>(index) + 0.5f) * span / static_cast<float>(count);
        if (std::fabs(y - gapAt) < gap / 2) continue;
        auto* packet = FreePacket(game);
        if (!packet) return;
        const float x = fromLeft ? -size : court.width + size;
        *packet = {true, Kind::Block, x, y, size, size, fromLeft ? pace : -pace, 0.0f, game.now, 0};
    }
}

// A laser through the core (give or take), across or at a slant.
template <class Random>
void SpawnLaser(Game& game, float angle, unsigned warnMs, Random& random)
{
    auto* laser = FreeLaser(game);
    if (!laser) return;
    const auto& court = game.court;
    const float jitter = court.line * 0.3f;
    const float x = std::clamp(game.coreX + arcade::Uniform(random, -jitter, jitter), 0.0f, court.width);
    const float y = std::clamp(game.coreY + arcade::Uniform(random, -jitter, jitter), court.Top(), court.height);
    *laser = {true, x, y, angle, court.line * 0.8f, game.now, game.now + warnMs, false};
    game.feedback.Sound(arcade::sfx::lock);
}

template <class Random>
float LaserAngle(const Game& game, Random& random)
{
    if (static_cast<int>(random(100)) < game.skill.slantPercent) {
        const float slant = arcade::Uniform(random, 0.45f, 1.1f);
        return random(2) == 0 ? slant : kPi - slant;
    }
    return random(2) == 0 ? 0.0f : kPi / 2;
}

// A hexagon's three lasers for its next volley.
inline void ArmHex(Game& game, Hex& hex, unsigned warnMs)
{
    hex.warnAt = game.now;
    hex.fireAt = game.now + warnMs;
    for (int ray = 0; ray < 3; ++ray) {
        auto* laser = FreeLaser(game);
        if (!laser) break;
        *laser = {true, hex.x, hex.y, hex.angle + kPi / 3 * static_cast<float>(ray), game.court.line * 0.6f,
                  hex.warnAt, hex.fireAt, false};
        laser->hex = true;
        game.feedback.Sound(arcade::sfx::lock);
    }
}

template <class Random>
void SpawnHex(Game& game, Random& random)
{
    for (auto& hex : game.hexes) {
        if (hex.on) continue;
        const auto& court = game.court;
        hex.on = true;
        FarSpot(game, court.line * kKeepLines, court.line * 2.0f, random, hex.x, hex.y);
        hex.angle = arcade::Uniform(random, 0.0f, kPi / 3);
        hex.rounds = (std::max)(game.skill.hexRounds, 1);
        ArmHex(game, hex, game.skill.warnMs + kHexWarnMs);
        return;
    }
}

// A sweep: a ray from just outside an edge, far from the core, that turns through the core's
// spot. Its warning shows where it starts and where it stops; the start is a short step away, so
// the way out is back across it before it lights (or far ahead past the stop).
template <class Random>
void SpawnSweep(Game& game, Random& random)
{
    auto* laser = FreeLaser(game);
    if (!laser) return;
    const auto& court = game.court;
    float x = 0;
    float y = 0;
    EdgeSpot(game, court.line * kSweepKeepLines, random, x, y);
    const float toCore = std::atan2(game.coreY - y, game.coreX - x);
    const float distance = (std::max)(std::hypot(game.coreX - x, game.coreY - y), court.line);
    const float offset = court.line * arcade::Uniform(random, kSweepNearLines, kSweepFarLines);
    const float way = random(2) == 0 ? 1.0f : -1.0f;
    const float start = toCore - way * (std::min)(std::asin((std::min)(offset / distance, 1.0f)), kSweepArc * 0.7f);
    const unsigned warnAt = game.now;
    *laser = {true, x, y, start, court.line * 0.7f, warnAt, warnAt + game.skill.warnMs + kSweepWarnMs, false,
              way * kSweepArc * 1000.0f / static_cast<float>(kSweepMs), kSweepMs, true};
    game.feedback.Sound(arcade::sfx::lock);
}

template <class Random>
void SpawnBomb(Game& game, Random& random)
{
    for (auto& bomb : game.bombs) {
        if (bomb.on) continue;
        const auto& court = game.court;
        bomb.on = true;
        FarSpot(game, court.line * kKeepLines, court.line * 1.5f, random, bomb.x, bomb.y);
        EdgeSpot(game, 0.0f, random, bomb.fromX, bomb.fromY);
        bomb.spin = arcade::Uniform(random, 0.0f, 2 * kPi);
        bomb.launchAt = game.now;
        bomb.landAt = game.now + kBombFlightMs;
        bomb.blowAt = bomb.landAt + kBombFuseMs + (game.skill.shards <= 9 ? 200u : 0u);
        return;
    }
}

template <class Random>
void SpawnMissile(Game& game, Random& random)
{
    auto* packet = FreePacket(game);
    if (!packet) return;
    const auto& court = game.court;
    float x = 0;
    float y = 0;
    EdgeSpot(game, court.line * 8.0f, random, x, y);
    const float pace = Pace(game) * kMissilePace;
    const float heading = std::atan2(game.coreY - y, game.coreX - x);
    const float size = court.Missile();
    *packet = {true, Kind::Missile, x, y, size, size, std::cos(heading) * pace, std::sin(heading) * pace, game.now,
               game.now + kMissileHomeMs, game.skill.splitMissiles};
    game.feedback.Sound(arcade::sfx::homing);
}

// The kinds the level has, the time allows and the pool has room for; their pick by weight.
template <class Random>
bool PickSpecial(const Game& game, unsigned elapsed, Random& random, Special& picked)
{
    std::array<int, kSpecialKinds> weights = game.skill.weights;
    const std::size_t freeLasers = kLasers - Active(game.lasers);
    const auto missiles = std::count_if(game.packets.begin(), game.packets.end(),
                                        [](const Packet& packet) { return packet.on && packet.kind == Kind::Missile; });
    if (freeLasers < 1) weights[static_cast<std::size_t>(Special::Laser)] = 0;
    if (freeLasers < 1) weights[static_cast<std::size_t>(Special::Sweep)] = 0;
    if (freeLasers < 2) weights[static_cast<std::size_t>(Special::Cross)] = 0;
    if (freeLasers < 3 || Active(game.hexes) >= kHexes) weights[static_cast<std::size_t>(Special::Hex)] = 0;
    if (Active(game.bombs) >= kBombs) weights[static_cast<std::size_t>(Special::Bomb)] = 0;
    if (missiles >= 2) weights[static_cast<std::size_t>(Special::Missile)] = 0;
    int total = 0;
    for (std::size_t kind = 0; kind < kSpecialKinds; ++kind) {
        if (elapsed < kSpecialFromMs[kind]) weights[kind] = 0;
        total += weights[kind];
    }
    if (total <= 0) return false;
    int roll = static_cast<int>(random(static_cast<std::size_t>(total)));
    for (std::size_t kind = 0; kind < kSpecialKinds; ++kind) {
        if (roll < weights[kind]) {
            picked = static_cast<Special>(kind);
            return true;
        }
        roll -= weights[kind];
    }
    return false;
}

template <class Random>
void SpawnSpecial(Game& game, Special special, Random& random)
{
    const unsigned warn = game.skill.warnMs;
    switch (special) {
    case Special::Laser: {
        const float angle = LaserAngle(game, random);
        const bool slanted = angle != 0.0f && angle != kPi / 2;
        SpawnLaser(game, angle, warn + (slanted ? kSlantWarnMs : 0u), random);
        break;
    }
    case Special::Cross: {
        // Two lasers square to each other, across or (on the harder locks) slanted.
        const bool slanted = static_cast<int>(random(100)) < game.skill.slantPercent;
        const float angle = slanted ? kPi / 4 : 0.0f;
        SpawnLaser(game, angle, warn + (slanted ? kSlantWarnMs : 0u), random);
        SpawnLaser(game, angle + kPi / 2, warn + (slanted ? kSlantWarnMs : 0u), random);
        break;
    }
    case Special::Bomb: SpawnBomb(game, random); break;
    case Special::Missile: SpawnMissile(game, random); break;
    case Special::Hex: SpawnHex(game, random); break;
    case Special::Sweep: SpawnSweep(game, random); break;
    }
}

// Whether a circle at (x, y) of `radius` touches the box.
inline bool Touches(float x, float y, float radius, float boxX, float boxY, float width, float height)
{
    const float nearX = std::clamp(x, boxX - width / 2, boxX + width / 2);
    const float nearY = std::clamp(y, boxY - height / 2, boxY + height / 2);
    return (x - nearX) * (x - nearX) + (y - nearY) * (y - nearY) < radius * radius;
}

// Turns `heading` toward `goal` by at most `most` radians.
inline float TurnToward(float heading, float goal, float most)
{
    float delta = goal - heading;
    while (delta > kPi) delta -= 2 * kPi;
    while (delta < -kPi) delta += 2 * kPi;
    return heading + std::clamp(delta, -most, most);
}

template <class Random>
void Blow(Game& game, Bomb& bomb, Random& random)
{
    const auto& court = game.court;
    bomb.on = false;
    const float speed = ShardSpeed(game);
    const float size = court.Shard();
    for (const bool second : {false, true}) {
        if (second && !game.skill.secondRing) break;
        for (int index = 0; index < game.skill.shards; ++index) {
            auto* packet = FreePacket(game);
            if (!packet) return;
            const float angle = ShardAngle(game, bomb, index, second);
            const float pace = speed * (second ? kSecondRingPace : 1.0f);
            *packet = {true, Kind::Shard, bomb.x, bomb.y, size, size, std::cos(angle) * pace, std::sin(angle) * pace,
                       game.now, 0};
        }
    }
    arcade::Burst(game.sparks, game.now, bomb.x, bomb.y, 5, 0.0f, kPi, court.line * 5, true, random);
    AddBlast(game, bomb.x, bomb.y, court.line * 3.2f);
}

// A missile done homing bursts into a fan of three shards along its way, if it is far enough
// from the core for the fan's gaps to be wider than the core.
template <class Random>
void Split(Game& game, Packet& missile, Random& random)
{
    const auto& court = game.court;
    missile.splits = false;
    if (std::hypot(missile.x - game.coreX, missile.y - game.coreY) < court.line * kSplitKeepLines) return;
    const float heading = std::atan2(missile.speedY, missile.speedX);
    const float pace = std::hypot(missile.speedX, missile.speedY) * kSplitPace;
    const float size = court.Shard();
    const Packet from = missile;
    missile.on = false;
    game.feedback.Sound(arcade::sfx::glitch);
    for (int index = -1; index <= 1; ++index) {
        auto* packet = FreePacket(game);
        if (!packet) break;
        const float angle = heading + kSplitSpread * static_cast<float>(index);
        *packet = {true, Kind::Shard, from.x, from.y, size, size, std::cos(angle) * pace, std::sin(angle) * pace, game.now, 0};
    }
    arcade::Burst(game.sparks, game.now, from.x, from.y, 3, heading, 0.6f, court.line * 4, true, random);
    AddBlast(game, from.x, from.y, court.line * 1.6f);
}

// One step. (targetX, targetY) is the point the core glides to (the mouse, or the glyph under
// the gamepad's cursor). Coordinates outside the court slide along its edges.
template <class Random>
Event Step(Game& game, unsigned now, float targetX, float targetY, Random&& random)
{
    auto& fx = game.feedback;
    fx.BeginFrame();
    const unsigned previous = game.now;
    const auto& court = game.court;
    const float seconds = std::clamp(static_cast<float>(static_cast<int>(now - game.now)) / 1000.0f, 0.0f, 0.05f);
    game.now = now;
    arcade::StepSparks(game.sparks, now, seconds, court.height * 0.9f);
    for (auto& dot : game.trail) {
        if (dot.glyph && random(6) == 0) dot.glyph = arcade::RainGlyph(random);
    }
    if (game.winner) {
        // Fireworks after a win.
        if (game.winner == 1 && game.burstsDone < 3 && now - game.overAt >= 450 * game.burstsDone) {
            ++game.burstsDone;
            arcade::Burst(game.sparks, now, arcade::Uniform(random, court.width * 0.2f, court.width * 0.8f),
                          arcade::Uniform(random, court.height * 0.25f, court.height * 0.5f), 8, 0.0f, kPi,
                          court.height * 0.9f, true, random);
        }
        return Event::None;
    }

    // The core glides after its target, kept inside the play area.
    if (std::isfinite(targetX) && std::isfinite(targetY)) {
        const float radius = court.Radius();
        const float toX = std::clamp(targetX, radius, court.width - radius) - game.coreX;
        const float toY = std::clamp(targetY, court.Top() + radius, court.height - radius) - game.coreY;
        const float share = 1.0f - std::exp(-kCoreRate * seconds);
        float stepX = toX * share;
        float stepY = toY * share;
        const float length = std::hypot(stepX, stepY);
        const float top = kCoreTopSpeed * court.height * seconds;
        if (length > top) {
            stepX *= top / length;
            stepY *= top / length;
        }
        const float fromX = game.coreX;
        const float fromY = game.coreY;
        game.coreX += stepX;
        game.coreY += stepY;
        if (std::hypot(toX - stepX, toY - stepY) < 0.5f) {
            game.coreX = fromX + toX;
            game.coreY = fromY + toY;
        }
        const auto& last = game.trail[(game.trailNext + kTrail - 1) % kTrail];
        if (std::hypot(game.coreX - fromX, game.coreY - fromY) > 0.01f &&
            (!last.glyph || std::hypot(game.coreX - last.x, game.coreY - last.y) >= court.line * 0.45f)) {
            game.trail[game.trailNext] = {game.coreX, game.coreY, now, arcade::RainGlyph(random)};
            game.trailNext = (game.trailNext + 1) % kTrail;
        }
    }

    const unsigned elapsed = now - game.start;
    if (elapsed >= game.skill.durationMs) {
        // Decrypted: the fire breaks up into sparks.
        game.winner = 1;
        game.overAt = now;
        int bursts = 0;
        for (auto& packet : game.packets) {
            if (!packet.on) continue;
            if (bursts++ < 6) arcade::Burst(game.sparks, now, packet.x, packet.y, 2, 0.0f, kPi, court.line * 3, false, random);
            packet.on = false;
        }
        for (auto& laser : game.lasers) laser.on = false;
        for (auto& hex : game.hexes) hex.on = false;
        for (auto& bomb : game.bombs) {
            if (bomb.on) arcade::Burst(game.sparks, now, bomb.x, bomb.y, 3, 0.0f, kPi, court.line * 3, false, random);
            bomb.on = false;
        }
        return Event::Over;
    }

    // New fire, except in the last stretch.
    const unsigned finalStretch = game.skill.durationMs * 9 / 10;
    if (previous - game.start < finalStretch && elapsed >= finalStretch) fx.Sound(arcade::sfx::progress);
    const bool calm = elapsed + kCalmEndMs >= game.skill.durationMs;
    if (!calm && static_cast<int>(now - game.nextSpawn) >= 0) {
        const bool volley = elapsed >= kVolleyFromMs && static_cast<int>(random(100)) < game.skill.volleyPercent;
        if (volley) {
            SpawnVolley(game, random);
        } else {
            SpawnPacket(game, random);
        }
        game.nextSpawn = now + SpawnGap(game) * (volley ? 3u : 1u);
    }
    if (!calm && static_cast<int>(now - game.nextSpecial) >= 0) {
        Special special = Special::Laser;
        const bool picked = PickSpecial(game, elapsed, random, special);
        if (picked) SpawnSpecial(game, special, random);
        // A cross, a hexagon or a sweep is worth more than one laser: the next special waits longer.
        const bool big = picked && (special == Special::Cross || special == Special::Hex || special == Special::Sweep);
        game.nextSpecial = now + game.skill.specialMs * (big ? 3u : 2u) / 2u + static_cast<unsigned>(random(400));
    }

    Event event = Event::None;
    for (auto& packet : game.packets) {
        if (!packet.on) continue;
        if (packet.kind == Kind::Missile && static_cast<int>(now - packet.homeUntil) < 0) {
            const float pace = std::hypot(packet.speedX, packet.speedY);
            const float heading = TurnToward(std::atan2(packet.speedY, packet.speedX),
                                             std::atan2(game.coreY - packet.y, game.coreX - packet.x),
                                             game.skill.missileTurn * seconds);
            packet.speedX = std::cos(heading) * pace;
            packet.speedY = std::sin(heading) * pace;
        }
        if (packet.kind == Kind::Missile && packet.splits && static_cast<int>(now - packet.homeUntil) >= 0) {
            Split(game, packet, random);
            if (!packet.on) continue;
        }
        packet.x += packet.speedX * seconds;
        packet.y += packet.speedY * seconds;
        const float margin = (std::max)(packet.width, packet.height) + court.line;
        if (packet.x < -margin || packet.x > court.width + margin || packet.y < court.Top() - margin ||
            packet.y > court.height + margin) {
            packet.on = false;
        }
    }
    for (auto& bomb : game.bombs) {
        if (!bomb.on) continue;
        if (static_cast<int>(now - bomb.blowAt) >= 0) {
            const float distance = std::hypot(bomb.x - game.coreX, bomb.y - game.coreY);
            const float kick = std::clamp(4.f - 4.f * distance / court.height, .6f, 3.5f);
            fx.shake.Kick(now, bomb.x < game.coreX ? kick : -kick, kick * .6f, 130);
            fx.Sound(arcade::sfx::blast);
            Blow(game, bomb, random);
            event = Event::Fire;
        } else {
            const int beat = FuseBeat(bomb, now);
            const int last = FuseBeat(bomb, previous);
            if (beat >= 0 && (last < 0 || beat / 2 != last / 2)) fx.Sound(arcade::sfx::tick);
        }
    }
    for (auto& laser : game.lasers) {
        if (!laser.on) continue;
        if (!laser.fired && static_cast<int>(now - laser.fireAt) >= 0) {
            laser.fired = true;
            fx.Sound(arcade::sfx::beam);
            if (laser.hex) fx.shake.Kick(now, 1, -2, 105);
            else if (laser.ray) fx.shake.Kick(now, 1.5f, 0, 95);
            event = Event::Fire;
            // Sparks where the beam meets the edges.
            float from = 0;
            float to = 0;
            if (LaserSpan(laser, laser.angle, court, from, to)) {
                const float directionX = std::cos(laser.angle);
                const float directionY = std::sin(laser.angle);
                const float speed = court.line * 4;
                arcade::Burst(game.sparks, now, laser.x + directionX * from, laser.y + directionY * from, 2,
                              laser.angle, 0.8f, speed, false, random);
                arcade::Burst(game.sparks, now, laser.x + directionX * to, laser.y + directionY * to, 2,
                              laser.angle + kPi, 0.8f, speed, false, random);
            }
        }
        if (laser.fired && now - laser.fireAt >= laser.fireMs + kBeamFadeMs) laser.on = false;
    }
    for (auto& hex : game.hexes) {
        if (!hex.on || static_cast<int>(now - hex.fireAt) < 0 || now - hex.fireAt < kFireMs + kBeamFadeMs) continue;
        // The next volley turns half a gap, onto where the last one's gaps were.
        if (--hex.rounds > 0) {
            hex.angle += kPi / 6;
            ArmHex(game, hex, game.skill.warnMs);
        } else {
            hex.on = false;
        }
    }

    // A hit takes a shield, unless the core is still untouchable from the last one.
    if (static_cast<int>(now - game.safeUntil) >= 0) {
        const float radius = court.Radius();
        bool hit = false;
        for (auto& packet : game.packets) {
            if (packet.on && Touches(game.coreX, game.coreY, radius, packet.x, packet.y, packet.width, packet.height)) {
                packet.on = false;
                arcade::Burst(game.sparks, now, packet.x, packet.y, 4, 0.0f, kPi, court.line * 4, false, random);
                hit = true;
                break;
            }
        }
        for (const auto& laser : game.lasers) {
            if (!hit) hit = Burns(laser, now, game.coreX, game.coreY, radius);
        }
        if (hit) {
            --game.shields;
            game.hitAt = now;
            game.safeUntil = now + kInvulnerableMs;
            arcade::Burst(game.sparks, now, game.coreX, game.coreY, 6, 0.0f, kPi, court.line * 5, true, random);
            AddBlast(game, game.coreX, game.coreY, court.line * 2.4f);
            event = Event::Hit;
            if (game.shields <= 0) {
                fx.Sound(arcade::sfx::powerDown);
                fx.shake.Kick(now, 8, -6, 380);
                game.winner = 2;
                game.overAt = now;
                return Event::Over;
            }
            fx.Sound(arcade::sfx::shieldHit);
            fx.shake.Kick(now, game.shields == 1 ? -5.f : 5.f, 3.5f, kShakeMs);
        }
    }
    return event;
}

// "%d" in the text takes the number.
inline std::string WithPercent(std::string_view text, int number)
{
    std::string shown(text);
    const auto at = shown.find("%d");
    if (at != std::string::npos) shown.replace(at, 2, std::to_string(number));
    return shown;
}

// A warning line blinks faster as its shot nears.
inline float WarnAlpha(unsigned now, unsigned warnAt, unsigned fireAt)
{
    const int left = static_cast<int>(fireAt - now);
    const unsigned beat = left < 200 ? 50u : 90u;
    return ((now - warnAt) / beat) % 2 == 0 ? 0.85f : 0.3f;
}

// How the court is framed. Fullscreen draws its own pause hint (the header is hidden) and fills
// the surface's free strips on each side of the court (margin, in court pixels) with rails.
struct Chrome {
    bool full = false;
    std::string_view pause;
    float margin = 0;
};

// Depths: larger draws closer. Warnings sit under the fire, the core's shields over it.
namespace depth {
constexpr float grid = 1.25f, frame = 1.5f, wedge = 1.625f, warn = 1.75f, halo = 2.f, beam = 2.25f,
                beamCore = 2.375f, cap = 2.5f, hex = 2.625f, bomb = 2.75f, streak = 2.875f, packet = 3.f,
                packetTop = 3.125f, blast = 3.25f, orbit = 3.5f, hud = 4.f, hudTop = 4.125f, veil = 4.5f;
}

// Warnings are gold; the last moment before a shot they turn red.
constexpr unsigned kGold = 0xFFC961;
constexpr unsigned kDanger = 0xFF796C;
constexpr unsigned kFinalWarnMs = 160;

// The dump behind the play: rows of cipher that turn to plain text, top down, as the bar fills.
constexpr std::size_t kDumpRows = 12;
constexpr std::array<std::string_view, kDumpRows> kPlain{{
    "ROBCO INDUSTRIES UNIFIED OPERATING SYSTEM",
    "COPYRIGHT 2075-2077 ROBCO INDUSTRIES",
    "> SET TERMINAL/INQUIRE",
    "> SET FILE/PROTECTION=OWNER:RWED ACCOUNTS.F",
    "> SET HALT RESTART/MAINT",
    "LOADING KEYSTREAM ... OK",
    "> RUN DEBUG/ACCOUNTS.F",
    "SESSION KEY FOUND IN BLOCK 0x3A",
    "CHECKSUM VERIFIED",
    "ROUTING PRIVILEGES TO LOCAL USER",
    "LOCKOUT COUNTER CLEARED",
    "WELCOME TO ROBCO TERMLINK",
}};

inline std::string DumpRow(std::size_t row, std::size_t length, float decoded, unsigned now)
{
    static constexpr char kHex[] = "0123456789ABCDEF";
    const unsigned address = 0xF4A0u + static_cast<unsigned>(row) * 0x1Cu;
    std::string text = "0x";
    for (int shift = 12; shift >= 0; shift -= 4) text += kHex[(address >> shift) & 15u];
    text += "  ";
    const std::size_t head = text.size();
    const std::size_t cut = head + static_cast<std::size_t>(decoded * static_cast<float>(length - head));
    const auto plain = kPlain[row % kDumpRows];
    for (std::size_t at = head; at < length; ++at) {
        const auto k = static_cast<unsigned>(at);
        if (at < cut) {
            const std::size_t index = at - head;
            text += index < plain.size() ? plain[index] : '.';
        } else if (at < cut + 3 && decoded > 0.0f) {
            text += arcade::kRainGlyphs[static_cast<std::size_t>(
                arcade::gfx::Noise(k * 31u + static_cast<unsigned>(row), now / 50u) * 16.99f)];
        } else if ((at - head) % 3 == 2) {
            text += ' ';
        } else {
            // A row re-rolls a few of its bytes now and then (each change rebuilds its text tile).
            const unsigned beat = now / (400u + static_cast<unsigned>(row) * 27u);
            const bool rolls = arcade::gfx::Noise(static_cast<unsigned>(row) * 7u + k / 3u, beat) < 0.25f;
            text += kHex[static_cast<std::size_t>(
                arcade::gfx::Noise(static_cast<unsigned>(row) * 131u + k, rolls ? beat : 0u) * 15.99f)];
        }
    }
    return text;
}

// What the pool shows. progressText has %d for the percent. The play's pieces go in first and
// always fit; the dressing follows, each part only when the pool has room for all of it.
template <class Random>
arcade::Frame View(const Game& game, std::string_view progressText, std::string_view winText, std::string_view loseText,
                   Random&& random, const Chrome& chrome = {})
{
    using namespace arcade::gfx;
    const auto& court = game.court;
    const float W = court.width, H = court.height, L = court.line, u = H / 476.0f;
    const unsigned now = game.now;
    arcade::Frame frame;
    arcade::Painter painter{frame};
    const Canvas canvas{painter};
    // The dressing always leaves the pool's last slot free.
    const auto room = [&](std::size_t boxes, std::size_t beams, std::size_t glyphs = 0) {
        return canvas.Fits(boxes + 1, beams + 1, glyphs ? glyphs + 1 : 0);
    };
    const auto rect = [&](float z, float x, float y, float w, float h, float alpha, float light = 0.0f, unsigned rgb = 0u) {
        canvas.At(z).Rect({x, y}, w, h, {rgb, alpha, light});
    };
    const auto turned = [&](float z, float x, float y, float size, float angle, float alpha, float light = 0.0f,
                            unsigned rgb = 0u) {
        canvas.At(z).Turned({x, y}, size, size, angle, {rgb, alpha, light});
    };
    const unsigned sinceHit = game.hitAt ? now - game.hitAt : ~0u;
    const bool lost = game.winner == 2;
    const bool won = game.winner == 1;
    const unsigned sinceOver = game.winner ? now - game.overAt : 0;
    // The screen powers down after a loss.
    const float dim = lost ? (std::max)(0.2f, 1.0f - static_cast<float>(sinceOver) / 900.0f) : 1.0f;
    const float share = static_cast<float>(Elapsed(game)) / static_cast<float>(game.skill.durationMs);

    game.feedback.shake.Draw(frame, now, W, H);

    // Behind: the dump (always in the first slots, so its tiles keep their text and font), the
    // core's trail and the sparks.
    if (!won) {
        const float span = H - court.Top();
        const std::size_t length = static_cast<std::size_t>(std::clamp(W * 0.9f / (court.glyph * 0.75f), 24.0f, 60.0f));
        for (std::size_t row = 0; row < kDumpRows; ++row) {
            const float rows = static_cast<float>(kDumpRows);
            const float top = static_cast<float>(row) / rows, bottom = static_cast<float>(row + 1) / rows;
            const float decoded = std::clamp((share - top) / (bottom - top), 0.0f, 1.0f);
            const bool front = decoded > 0.0f && decoded < 1.0f;
            const float alpha = (front ? 0.28f : decoded >= 1.0f ? 0.15f : 0.075f) * dim;
            arcade::Glyph glyph{true, W / 2, court.Top() + (static_cast<float>(row) + 0.5f) * span / rows, alpha,
                                front ? 0.3f : 0.0f, DumpRow(row, length, decoded, now)};
            glyph.font = 3;
            glyph.fit = {W * 0.94f, L * 0.8f};
            painter.AddBack(glyph);
        }
    }
    for (const auto& dot : game.trail) {
        const unsigned age = now - dot.at;
        if (!dot.glyph || age >= kTrailMs || lost) continue;
        const float life = arcade::Fade(age, kTrailMs);
        painter.AddBack({true, dot.x, dot.y, 0.7f * life, life > 0.8f ? 0.4f : 0.0f, std::string(1, dot.glyph)});
    }
    arcade::DrawSparks(game.sparks, now, painter);

    if (won) {
        arcade::DrawConnectTransition(painter, W, H, sinceOver, winText);
        return frame;
    }

    // --- The play.
    // The readout: "DECRYPTING: n%", a bar of cells, the pause hint (fullscreen) and the shields.
    const int percent = Percent(game);
    const std::string progress = WithPercent(progressText, percent);
    const float hudY = court.Hud() / 2;
    const float textWidth = static_cast<float>(progress.size()) * court.glyph;
    const float near100 = percent >= 90 && !game.winner ? 0.35f + 0.35f * std::sin(static_cast<float>(now) / 70.0f) : 0.0f;
    painter.AddFront({true, court.glyph * 0.5f + textWidth / 2, hudY, dim, near100 * 0.6f, progress});
    if (!lost) {
        const bool safe = static_cast<int>(now - game.safeUntil) < 0;
        const float alpha = safe && (now / 100) % 2 == 1 ? 0.3f : 1.0f;
        painter.AddFront({true, game.coreX, game.coreY, alpha, arcade::Fade(sinceHit, 220) * 0.9f, std::string(kCore)});
    }
    const float shield = L * 0.42f;
    const float shieldStep = L * 0.62f;
    const float shieldsLeft = W - court.glyph * 0.5f - shieldStep * (kShields - 1) - shield / 2;
    float barRight = shieldsLeft - court.glyph * 1.2f;
    if (chrome.full && !chrome.pause.empty() && !game.winner) {
        const float pauseRight = shieldsLeft - shield / 2 - court.glyph * 0.6f;
        const float pauseWidth = 130 * u;
        painter.AddFront({true, pauseRight - pauseWidth / 2, hudY, 0.6f, 0.0f, std::string(chrome.pause), 0u, 3,
                          {pauseWidth, L * 0.7f}});
        barRight = pauseRight - pauseWidth - court.glyph * 0.6f;
    }
    const float barLeft = court.glyph * 1.5f + textWidth;
    const float barHeight = L * 0.42f;
    rect(depth::hud, W / 2, court.Hud() + 1, W, 2.0f, 0.6f * dim);
    if (barRight > barLeft + court.glyph * 2) {
        const float barWidth = barRight - barLeft;
        const int cells = std::clamp(static_cast<int>(barWidth / (L * 0.45f)), 8, 40);
        const float cell = barWidth / static_cast<float>(cells);
        const float filled = share * static_cast<float>(cells);
        for (int i = 0; i < cells; ++i) {
            const float x = barLeft + (static_cast<float>(i) + 0.5f) * cell;
            const float part = std::clamp(filled - static_cast<float>(i), 0.0f, 1.0f);
            if (part >= 1.0f) {
                rect(depth::hudTop, x, hudY, cell - 2 * u, barHeight, 0.9f * dim, near100);
            } else if (part > 0.0f) {
                const bool flicker = Noise(static_cast<unsigned>(i), now / 60u) > 0.5f;
                rect(depth::hudTop, x, hudY, cell - 2 * u, barHeight, (0.35f + 0.5f * part) * dim, flicker ? 0.7f : 0.2f);
            } else {
                rect(depth::hud, x, hudY, cell - 2 * u, barHeight, 0.55f * dim, -0.65f);
            }
        }
        // Brackets at the ends and a gold mark where the last stretch begins.
        for (const float side : {-1.0f, 1.0f}) {
            const float x = side < 0 ? barLeft - 2 * u : barRight + 2 * u;
            rect(depth::hud, x, hudY, 2 * u, barHeight + 6 * u, 0.8f * dim);
            for (const float end : {-1.0f, 1.0f}) {
                rect(depth::hud, x - side * 3 * u, hudY + end * (barHeight / 2 + 2 * u), 6 * u, 2 * u, 0.8f * dim);
            }
        }
        const float mark = barLeft + barWidth * 0.9f;
        rect(depth::hudTop, mark, hudY - barHeight / 2 - 3 * u, 2 * u, 4 * u, 0.85f * dim, 0.0f, kGold);
        rect(depth::hudTop, mark, hudY + barHeight / 2 + 3 * u, 2 * u, 4 * u, 0.85f * dim, 0.0f, kGold);
    }
    for (int index = 0; index < kShields; ++index) {
        const bool kept = index < game.shields;
        // The shield just lost blinks out.
        const bool justLost = index == game.shields && sinceHit < 720;
        const float x = shieldsLeft + shieldStep * static_cast<float>(index);
        const float alpha = kept ? 0.95f : justLost ? 0.9f * arcade::Blink(sinceHit) : 0.3f;
        turned(depth::hud, x, hudY, shield * 0.82f, kPi / 4, alpha * dim, justLost ? 0.8f : kept ? 0.0f : -0.6f);
        if (kept) turned(depth::hudTop, x, hudY, shield * 0.3f, kPi / 4, 0.9f * dim, 0.7f);
    }

    // Lasers: a gold line while they warn (red at the very last), then a beam with a white core.
    struct Span { bool on; Point from, to; };
    const auto span = [&](const Laser& laser, float angle) {
        float from = 0;
        float to = 0;
        if (!LaserSpan(laser, angle, court, from, to)) return Span{false, {}, {}};
        const float cx = std::cos(angle), cy = std::sin(angle);
        return Span{true, {laser.x + cx * from, laser.y + cy * from}, {laser.x + cx * to, laser.y + cy * to}};
    };
    const auto line = [&](float z, const Span& s, float thick, Ink ink) {
        if (s.on) canvas.At(z).Line(s.from, s.to, thick, ink);
    };
    for (const auto& laser : game.lasers) {
        if (!laser.on) continue;
        if (!laser.fired) {
            const bool last = static_cast<int>(laser.fireAt - now) < static_cast<int>(kFinalWarnMs);
            const float warn = last ? 0.95f : WarnAlpha(now, laser.warnAt, laser.fireAt);
            line(depth::warn, span(laser, laser.angle), (last ? 3.0f : 2.0f) * u, {last ? kDanger : kGold, warn * dim});
            if (laser.turn != 0.0f) {
                line(depth::warn, span(laser, AngleAt(laser, laser.fireAt + laser.fireMs)), 2.0f * u, {kGold, warn * 0.5f * dim});
            }
            continue;
        }
        const unsigned since = now - laser.fireAt;
        const float strength = since < laser.fireMs ? 1.0f : arcade::Fade(since - laser.fireMs, kBeamFadeMs);
        const float swell = since < 60 ? 0.6f + static_cast<float>(since) / 150.0f : 1.0f;
        const auto s = span(laser, AngleAt(laser, now));
        line(depth::beam, s, laser.thick * swell, {0u, 0.9f * strength * dim, 0.55f});
        line(depth::beamCore, s, (std::max)(2.0f, laser.thick * 0.3f), {0u, strength * dim, 1.0f});
        // Where a sweep has yet to go, faintly.
        if (laser.turn != 0.0f && since < laser.fireMs) {
            line(depth::warn, span(laser, AngleAt(laser, laser.fireAt + laser.fireMs)), 2.0f * u, {kGold, 0.35f * dim});
        }
    }

    // Hexagons: their outline unfolds while they warn and flashes as they fire.
    const auto hexSize = [&](const Hex& hex) {
        return L * 0.8f * (std::min)(static_cast<float>(now - hex.warnAt) / 220.0f, 1.0f);
    };
    for (const auto& hex : game.hexes) {
        if (!hex.on) continue;
        const bool firing = static_cast<int>(now - hex.fireAt) >= 0;
        const float size = hexSize(hex);
        const float strength = firing ? arcade::Fade(now - hex.fireAt, kFireMs + kBeamFadeMs) : 1.0f;
        const float white = firing ? 0.8f * strength : WarnAlpha(now, hex.warnAt, hex.fireAt) > 0.5f ? 0.5f : 0.0f;
        for (int side = 0; side < 6; ++side) {
            const float a = hex.angle + kPi / 3 * static_cast<float>(side);
            const float b = a + kPi / 3;
            canvas.At(depth::hex).Line({hex.x + std::cos(a) * size, hex.y + std::sin(a) * size},
                                       {hex.x + std::cos(b) * size, hex.y + std::sin(b) * size}, 3.0f * u,
                                       {0u, (firing ? strength : 0.95f) * dim, white});
        }
    }

    // Bombs: a turning square that flies in and ticks, the ticks closing in as the fuse burns.
    const auto bombTurn = [&](const Bomb& bomb) {
        const bool landed = static_cast<int>(now - bomb.landAt) >= 0;
        return static_cast<float>(now - bomb.launchAt) / 1000.0f * (landed ? 3.0f : 9.0f);
    };
    for (const auto& bomb : game.bombs) {
        if (!bomb.on) continue;
        float x = 0;
        float y = 0;
        BombAt(bomb, now, x, y);
        const bool landed = static_cast<int>(now - bomb.landAt) >= 0;
        const float turn = bombTurn(bomb);
        const float size = L * (landed ? 0.72f : 0.55f);
        const float white = landed && FuseBeat(bomb, now) % 2 == 0 ? 0.85f : 0.1f;
        canvas.At(depth::bomb).Turned({x, y}, size, size, bomb.spin + turn, {0u, 0.95f * dim, white});
        if (!landed) continue;
        const float fuse = float(bomb.blowAt - now) / float(bomb.blowAt - bomb.landAt);
        const float ring = L * (0.85f + 1.6f * fuse);
        for (int tick = 0; tick < 4; ++tick) {
            const float a = bomb.spin - turn * 0.7f + kPi / 2 * static_cast<float>(tick);
            painter.AddBeam({true, x + std::cos(a) * ring, y + std::sin(a) * ring, L * 0.5f, 2.0f * u, a + kPi / 2,
                             0.8f * dim, white * 0.6f, 0u, depth::bomb});
        }
    }

    // Packets and shards are boxes; missiles are darts with a head that blinks while it homes.
    const auto dart = [&](const Packet& packet) {
        const float heading = std::atan2(packet.speedY, packet.speedX);
        return Point{std::cos(heading), std::sin(heading)};
    };
    for (const auto& packet : game.packets) {
        if (!packet.on) continue;
        // A packet flashes as it comes in.
        const float fresh = arcade::Fade(now - packet.born, 160);
        if (packet.kind != Kind::Missile) {
            rect(depth::packet, packet.x, packet.y, packet.width, packet.height, 0.9f * dim,
                 (std::max)(fresh * 0.6f, packet.kind == Kind::Shard ? 0.3f : 0.0f));
            continue;
        }
        const auto d = dart(packet);
        const float length = L * 1.0f;
        painter.AddBeam({true, packet.x - d.x * length * 0.2f, packet.y - d.y * length * 0.2f, length, L * 0.3f,
                         std::atan2(d.y, d.x), 0.9f * dim, fresh * 0.6f, 0u, depth::packet});
        const int homeLeft = static_cast<int>(packet.homeUntil - now);
        // A missile about to split blinks fast and swells.
        const bool splitting = packet.splits && homeLeft < static_cast<int>(kSplitWarnMs);
        const float head = L * (splitting ? 0.42f : 0.3f);
        const bool lit = homeLeft > 0 && (now / (splitting ? 45 : 110)) % 2 == 0;
        rect(depth::packetTop, packet.x + d.x * length * 0.3f, packet.y + d.y * length * 0.3f, head, head, dim, lit ? 0.9f : 0.2f);
    }
    if (game.winner) {
        const std::string_view text = won ? winText : loseText;
        const std::string shown = won ? arcade::Decoding(text, sinceOver, random) : arcade::Glitching(text, sinceOver, random);
        const float alpha = !won && sinceOver < 600 && random(4) == 0 ? 0.35f : 1.0f;
        painter.AddLabel({true, W / 2, (court.Top() + H) / 2, alpha, shown});
    }
    // After a loss: rolling bars, then the picture collapses to a line and a dot.
    if (lost && sinceOver < 290) {
        const float fade = arcade::Fade(sinceOver, 290);
        for (unsigned i = 0; i < 6; ++i) {
            const float y = ((i * 37 + sinceOver / 22 * 19) % 101) * .01f * H;
            rect(depth::veil, W / 2, y, W, i % 2 ? 2.f : 6.f, .32f * fade, 1);
        }
    }
    if (lost && sinceOver >= 300 && sinceOver < 1100) {
        const float p = Progress(sinceOver - 300, 800);
        rect(depth::veil, W / 2, (court.Top() + H) / 2, W * (1 - EaseOut(p)) + 4 * u, 3 * u * (1 - p) + 1.5f * u,
             0.9f * (1 - p * 0.6f), 0.85f);
        if (p > 0.7f) rect(depth::veil, W / 2, (court.Top() + H) / 2, 6 * u, 6 * u, 1 - p, 1.0f);
    }

    // --- The dressing, most telling first.
    // Lasers: diamonds where a warning line meets the play area's edges; a fired beam gets a halo,
    // hot caps, glyphs spattering off its ends and, for a sweep, the afterglow of where it was.
    for (const auto& laser : game.lasers) {
        if (!laser.on) continue;
        const auto s = span(laser, laser.fired ? AngleAt(laser, now) : laser.angle);
        if (!s.on) continue;
        if (!laser.fired) {
            const bool last = static_cast<int>(laser.fireAt - now) < static_cast<int>(kFinalWarnMs);
            const unsigned rgb = last ? kDanger : kGold;
            const float spin = kPi / 4 + 0.6f * static_cast<float>(now - laser.warnAt) / 1000.0f;
            if (!room(2, 0)) break;
            if (!laser.ray) turned(depth::cap, s.from.x, s.from.y, L * 0.32f, spin, 0.9f * dim, 0.2f, rgb);
            turned(depth::cap, s.to.x, s.to.y, L * 0.32f, spin, 0.9f * dim, 0.2f, rgb);
            if (laser.ray && room(1, 16)) {
                // A sweep's pivot, and the wedge it will burn.
                turned(depth::cap, laser.x, laser.y, L * 0.5f, spin, 0.95f * dim, 0.3f, kGold);
                Ring(canvas.At(depth::wedge), {laser.x, laser.y}, L * 0.75f, 1.5f * u, {kGold, 0.5f * dim}, 10);
                const float end = AngleAt(laser, laser.fireAt + laser.fireMs);
                for (int k = 1; k < 5; ++k) {
                    const float a = laser.angle + (end - laser.angle) * static_cast<float>(k) / 5;
                    line(depth::wedge, span(laser, a), 1.0f * u, {kGold, 0.13f * dim});
                }
            }
            continue;
        }
        const unsigned since = now - laser.fireAt;
        const float strength = since < laser.fireMs ? 1.0f : arcade::Fade(since - laser.fireMs, kBeamFadeMs);
        if (!room(4, 1)) break;
        line(depth::halo, s, laser.thick * 1.9f, {0u, 0.16f * strength * dim, 0.2f});
        const float spin = kPi / 4 + 0.22f * std::sin(static_cast<float>(now) * 0.021f);
        for (int which = 0; which < 2; ++which) {
            const Point end = which ? s.to : s.from;
            if (laser.ray && which == 0) {
                turned(depth::cap, end.x, end.y, L * 0.55f, spin, strength * dim, 0.45f, kGold);
                continue;
            }
            turned(depth::cap, end.x, end.y, L * 0.55f, spin, strength * dim, 0.45f);
            turned(depth::cap + 0.0625f, end.x, end.y, L * 0.25f, spin, strength * dim, 1.0f);
            if (since < laser.fireMs) {
                for (int k = 0; k < 2 && room(0, 0, 1); ++k) {
                    static constexpr const char* kBits[] = {"1", "0", "*", "/", "|"};
                    const unsigned seed = static_cast<unsigned>(end.x * 7 + end.y * 13) + static_cast<unsigned>(k) * 977u;
                    const float p = Progress((since + static_cast<unsigned>(k) * 110u) % 260u, 260);
                    const float a = Noise(seed, (since + static_cast<unsigned>(k) * 110u) / 260u) * 2 * kPi;
                    const float reach = L * (0.4f + 1.2f * EaseOut(p));
                    canvas.TextBehind({end.x + std::cos(a) * reach, end.y + std::sin(a) * reach},
                                      kBits[static_cast<int>(Noise(seed, 7) * 4.99f)], {0u, 0.9f * (1 - p) * dim, 0.5f});
                }
            }
        }
        if (laser.turn != 0.0f && since < laser.fireMs + kBeamFadeMs && room(0, 3)) {
            for (int k = 1; k <= 3; ++k) {
                const unsigned back = static_cast<unsigned>(k) * 45u;
                if (since < back) break;
                line(depth::halo, span(laser, AngleAt(laser, now - back)), laser.thick * 0.5f,
                     {0u, 0.3f / static_cast<float>(k) * strength * dim, 0.3f});
            }
        }
    }
    // Bombs: brackets on the spot one will land on; once it has landed and is about to burst, gold
    // ticks along the lanes its shards will fly (the gaps between them are the way out).
    for (const auto& bomb : game.bombs) {
        if (!bomb.on) continue;
        const bool landed = static_cast<int>(now - bomb.landAt) >= 0;
        if (!landed) {
            const float p = Progress(now - bomb.launchAt, kBombFlightMs);
            if (room(8, 0)) Brackets(canvas.At(depth::frame), {bomb.x, bomb.y}, L * (2.4f - 1.2f * p), L * (2.4f - 1.2f * p), L * 0.4f, 2 * u,
                     {kGold, (0.4f + 0.5f * p) * dim});
            continue;
        }
        float x = 0;
        float y = 0;
        BombAt(bomb, now, x, y);
        const float turn = bombTurn(bomb);
        if (room(2, 0)) {
            turned(depth::bomb + 0.0625f, x, y, L * 0.4f, bomb.spin + turn, 0.9f * dim, -0.6f);
            turned(depth::bomb + 0.125f, x, y, L * 0.16f, bomb.spin + turn, dim, FuseBeat(bomb, now) % 2 == 0 ? 1.0f : 0.2f);
        }
        const int left = static_cast<int>(bomb.blowAt - now);
        const int lanes = game.skill.shards * (game.skill.secondRing ? 2 : 1);
        if (left < 520 && room(0, static_cast<std::size_t>(lanes))) {
            const float grow = 1.0f - static_cast<float>(left) / 520.0f;
            for (const bool second : {false, true}) {
                if (second && !game.skill.secondRing) break;
                for (int index = 0; index < game.skill.shards; ++index) {
                    const float a = ShardAngle(game, bomb, index, second);
                    const float from = L * (second ? 0.9f : 1.0f), to = from + L * (second ? 0.45f : 0.75f) * grow;
                    canvas.At(depth::frame).Line({x + std::cos(a) * from, y + std::sin(a) * from},
                                                 {x + std::cos(a) * to, y + std::sin(a) * to}, 2 * u,
                                                 {kGold, (second ? 0.45f : 0.85f) * (0.4f + 0.6f * grow) * dim});
                }
            }
        }
    }
    // Missiles: fins and a flickering exhaust; one about to split shows the fan it will become;
    // while any homes, gold brackets lock onto the core.
    bool homing = false;
    for (const auto& packet : game.packets) {
        if (!packet.on || packet.kind != Kind::Missile) continue;
        const int homeLeft = static_cast<int>(packet.homeUntil - now);
        homing = homing || homeLeft > 0;
        const auto d = dart(packet);
        const float heading = std::atan2(d.y, d.x);
        const Point tail{packet.x - d.x * L * 0.65f, packet.y - d.y * L * 0.65f};
        if (packet.splits && homeLeft < static_cast<int>(kSplitWarnMs) && room(0, 3)) {
            const Point nose{packet.x + d.x * L * 0.55f, packet.y + d.y * L * 0.55f};
            const float blink = (now / 45) % 2 == 0 ? 0.9f : 0.45f;
            for (int k = -1; k <= 1; ++k) {
                const float a = heading + kSplitSpread * static_cast<float>(k);
                canvas.At(depth::warn).Line(nose, {nose.x + std::cos(a) * L * 1.3f, nose.y + std::sin(a) * L * 1.3f}, 2 * u,
                                            {kGold, blink * dim});
            }
        }
        if (!room(3, 2)) continue;
        for (const float side : {-1.0f, 1.0f}) {
            const float a = heading + kPi + side * 0.55f;
            canvas.At(depth::packet).Line({tail.x + d.x * L * 0.25f, tail.y + d.y * L * 0.25f},
                                          {tail.x + std::cos(a) * L * 0.35f, tail.y + std::sin(a) * L * 0.35f}, 2.5f * u,
                                          {0u, 0.85f * dim});
        }
        for (int k = 0; k < 3; ++k) {
            const float back = L * (0.25f + 0.32f * static_cast<float>(k));
            const float flicker = 0.6f + 0.4f * Noise(static_cast<unsigned>(packet.born) + static_cast<unsigned>(k), now / 40u);
            rect(depth::streak, tail.x - d.x * back, tail.y - d.y * back, L * (0.26f - 0.06f * static_cast<float>(k)),
                 L * (0.26f - 0.06f * static_cast<float>(k)), (0.55f - 0.15f * static_cast<float>(k)) * flicker * dim, 0.3f);
        }
    }
    if (homing && !lost) {
        const float size = L * (1.7f + 0.15f * std::sin(static_cast<float>(now) / 90.0f));
        if (room(8, 0)) Brackets(canvas.At(depth::orbit), {game.coreX, game.coreY}, size, size, L * 0.35f, 2 * u, {kGold, 0.75f * dim});
    }
    // Shock rings where bombs burst, missiles split and the core was hit.
    for (const auto& blast : game.blasts) {
        if (!blast.on || now - blast.at >= kBlastMs) continue;
        const float p = Progress(now - blast.at, kBlastMs);
        if (!room(3, 14)) break;
        Ring(canvas.At(depth::blast), {blast.x, blast.y}, blast.size * (0.25f + 0.75f * EaseOut(p)), 2.5f * u * (1 - p) + u,
             {0u, 0.8f * (1 - p) * dim, 0.5f}, 14);
        if (p < 0.4f) Flash(canvas.At(depth::blast), {blast.x, blast.y}, blast.size * 0.5f * (1 - p), {0u, (1 - p / 0.4f), 0.8f});
    }
    // Packets: hollow frames with a lit bit, long ones split into bytes, a streak behind.
    for (const auto& packet : game.packets) {
        if (!packet.on || packet.kind == Kind::Missile) continue;
        const float shortSide = (std::min)(packet.width, packet.height), longSide = (std::max)(packet.width, packet.height);
        const int bytes = static_cast<int>(std::round(longSide / shortSide));
        if (!room(static_cast<std::size_t>(2 + (std::max)(bytes - 1, 0)), 1)) break;
        const float speed = std::hypot(packet.speedX, packet.speedY);
        if (speed > 1.0f) {
            const Point d{packet.speedX / speed, packet.speedY / speed};
            const float reach = (std::fabs(d.x) * packet.width + std::fabs(d.y) * packet.height) / 2;
            canvas.At(depth::streak).Line({packet.x - d.x * (reach + shortSide * 1.4f), packet.y - d.y * (reach + shortSide * 1.4f)},
                                          {packet.x - d.x * reach, packet.y - d.y * reach}, shortSide * 0.35f, {0u, 0.16f * dim, 0.1f});
        }
        if (packet.kind == Kind::Shard) {
            rect(depth::packetTop, packet.x, packet.y, shortSide * 0.4f, shortSide * 0.4f, dim, 0.9f);
            continue;
        }
        const float rim = (std::max)(2 * u, shortSide * 0.18f);
        rect(depth::packetTop, packet.x, packet.y, packet.width - 2 * rim, packet.height - 2 * rim, 0.85f * dim, -0.62f);
        const bool across = packet.width >= packet.height;
        for (int k = 1; k < bytes; ++k) {
            const float at = -longSide / 2 + longSide * static_cast<float>(k) / static_cast<float>(bytes);
            if (across) rect(depth::packetTop + 0.0625f, packet.x + at, packet.y, rim, packet.height - 2 * rim, 0.9f * dim);
            else rect(depth::packetTop + 0.0625f, packet.x, packet.y + at, packet.width - 2 * rim, rim, 0.9f * dim);
        }
        const bool on = Noise(static_cast<unsigned>(packet.born), now / 120u) > 0.35f;
        rect(depth::packetTop + 0.125f, packet.x, packet.y, shortSide * 0.22f, shortSide * 0.22f, (on ? 0.95f : 0.4f) * dim, 0.8f);
    }
    // Hexagons: an inner hexagon turning the other way, corner studs and a charge at the centre.
    for (const auto& hex : game.hexes) {
        if (!hex.on || !room(8, 6)) continue;
        const bool firing = static_cast<int>(now - hex.fireAt) >= 0;
        const float size = hexSize(hex);
        const float charge = firing ? 1.0f : Progress(now - hex.warnAt, hex.fireAt - hex.warnAt);
        const float strength = firing ? arcade::Fade(now - hex.fireAt, kFireMs + kBeamFadeMs) : 1.0f;
        const float back = hex.angle - static_cast<float>(now - hex.warnAt) / 600.0f;
        for (int side = 0; side < 6; ++side) {
            const float a = back + kPi / 3 * static_cast<float>(side), b = a + kPi / 3;
            canvas.At(depth::hex).Line({hex.x + std::cos(a) * size * 0.55f, hex.y + std::sin(a) * size * 0.55f},
                                       {hex.x + std::cos(b) * size * 0.55f, hex.y + std::sin(b) * size * 0.55f}, 1.5f * u,
                                       {0u, 0.6f * strength * dim, 0.2f});
            const float c = hex.angle + kPi / 3 * static_cast<float>(side);
            rect(depth::hex + 0.0625f, hex.x + std::cos(c) * size, hex.y + std::sin(c) * size, 5 * u, 5 * u, strength * dim,
                 firing ? 0.9f : 0.4f, firing ? 0u : kGold);
        }
        turned(depth::hex + 0.0625f, hex.x, hex.y, L * 0.45f * charge + u, hex.angle, strength * dim, 0.3f + 0.6f * charge);
        if (game.skill.hexRounds > 1 && hex.rounds > 1) turned(depth::hex + 0.125f, hex.x, hex.y, L * 0.14f, hex.angle, dim, 1.0f);
    }
    // The core's shields orbit it.
    if (!lost && game.shields > 0 && room(static_cast<std::size_t>(game.shields), 0)) {
        const bool safe = static_cast<int>(now - game.safeUntil) < 0;
        const float alpha = safe && (now / 100) % 2 == 1 ? 0.25f : 0.75f;
        for (int k = 0; k < game.shields; ++k) {
            const float a = static_cast<float>(now) * 0.0016f + 2 * kPi * static_cast<float>(k) / kShields;
            turned(depth::orbit, game.coreX + std::cos(a) * L * 0.8f, game.coreY + std::sin(a) * L * 0.8f, L * 0.17f, a,
                   alpha * dim, 0.3f);
        }
    }
    // A data pulse runs along the readout's rule.
    if (room(2, 0)) {
        const float run = static_cast<float>(now % 2200) / 2200.0f;
        rect(depth::hudTop, W * run, court.Hud() + 1, L * 1.6f, 2.0f, 0.8f * dim, 0.6f);
        rect(depth::hud, W * run, court.Hud() + 1, L * 3.2f, 4.0f, 0.2f * dim, 0.3f);
    }
    // The frame: corner brackets, a ruler down each side with a mark on every field line, and the
    // line where the dump is being decoded.
    if (room(8, 0)) Brackets(canvas.At(depth::frame), {W / 2, (court.Top() + H) / 2}, W - 8 * u, H - court.Top() - 8 * u, L * 0.9f, 2 * u,
             {0u, (0.45f + (percent >= 90 ? 0.4f * Pulse(now, 500) : 0.0f)) * dim});
    const int lines = static_cast<int>(std::round(H / L));
    if (room(static_cast<std::size_t>(2 * lines), 0)) {
        for (int k = 2; k <= lines; ++k) {
            const float y = L * static_cast<float>(k) - L / 2;
            for (const float side : {-1.0f, 1.0f}) {
                const float x = side < 0 ? 3 * u : W - 3 * u;
                rect(depth::frame, x, y, (k % 4 == 0 ? 10.0f : 5.0f) * u, 1.5f * u, 0.22f * dim);
            }
        }
    }
    if (room(2, 0)) {
        const float y = court.Top() + share * (H - court.Top());
        rect(depth::grid, W / 2, y, W, 2 * u, 0.2f * dim, 0.3f);
        rect(depth::grid, W / 2, y - 5 * u, W, 10 * u, 0.05f * dim);
    }
    // A faint grid.
    if (room(18, 0)) {
        for (int i = 1; i < 12; ++i) rect(depth::grid, W * static_cast<float>(i) / 12, (court.Top() + H) / 2, u, H - court.Top(), 0.04f * dim);
        for (int j = 1; j < 8; ++j) {
            rect(depth::grid, W / 2, court.Top() + (H - court.Top()) * static_cast<float>(j) / 8, W, u, 0.04f * dim);
        }
    }
    // Fullscreen: rails in the strips beside the court, a pulse running down each.
    if (chrome.margin >= 6 * u && room(26, 0)) {
        for (const int side : {-1, 1}) {
            const float x = side < 0 ? -chrome.margin / 2 : W + chrome.margin / 2;
            rect(depth::frame, x, H / 2, 1.5f * u, H * 0.9f, 0.22f * dim);
            for (int k = 1; k < 12; ++k) rect(depth::frame, x, H * static_cast<float>(k) / 12, chrome.margin * 0.45f, 1.2f * u, 0.25f * dim);
            const float run = static_cast<float>((now + (side < 0 ? 0u : 1500u)) % 3000) / 3000.0f;
            rect(depth::hud, x, H * (0.05f + 0.9f * run), 2.5f * u, 14 * u, 0.6f * dim, 0.5f);
        }
    }
    return frame;
}

}  // namespace decrypt
