#pragma once
#include "Arcade.h"

namespace sector {

constexpr float kWidth = 920, kHeight = 630, kHudY = 40, kDeck = 588, kMargin = 22;
constexpr float kScale = 1.1f;
constexpr unsigned kEndMs = 2100;
constexpr int kShields = 3;
constexpr int kWaveSlots = 8;

// 9 normal kinds (0..8) + 4 elite kinds (9..12).
enum class Kind {
    Scout, Diver, Fork, Predictor, Miner, Phaser,
    Bouncer, Splitter, Railer,
    Vortex, Pincer, Seeker, Aegis
};
constexpr int kNormalKinds = 9;
constexpr int kEliteKinds = 4;

inline bool IsElite(Kind k)
{
    return static_cast<int>(k) >= kNormalKinds;
}

enum class Shape { Stagger, Wedge, Wave, Inverted, Wings, Stairs };

struct Wave {
    Shape shape{};
    std::array<Kind, kWaveSlots> slots{};
    bool reverse = false;
};
using Waves = std::array<Wave, 3>;

template<class T, std::size_t N, class Random>
void Shuffle(std::array<T, N>& cards, Random& random)
{
    for (std::size_t n = N; n > 1; --n) std::swap(cards[n - 1], cards[random(n)]);
}

// Deal without replacement across waves, mixing in 1-2 elite ships on wider waves.
template<class Random>
Waves PlanWaves(int level, Random& random)
{
    constexpr int counts[5][3] = {{2, 2, 2}, {2, 2, 3}, {2, 3, 3}, {3, 3, 3}, {3, 3, 4}};
    // Elites per wave by difficulty (0..4): intro stays light, Very Hard brings 2 elites on wave 3.
    constexpr int elites[5][3] = {{0, 0, 1}, {0, 1, 1}, {0, 1, 1}, {1, 1, 2}, {1, 2, 2}};
    std::array shapes{Shape::Stagger, Shape::Wedge, Shape::Wave, Shape::Inverted, Shape::Wings, Shape::Stairs};
    std::array normals{
        Kind::Scout, Kind::Diver, Kind::Fork, Kind::Predictor, Kind::Miner, Kind::Phaser,
        Kind::Bouncer, Kind::Splitter, Kind::Railer
    };
    std::array eliteDeck{Kind::Vortex, Kind::Pincer, Kind::Seeker, Kind::Aegis};
    Shuffle(shapes, random);
    Shuffle(normals, random);
    Shuffle(eliteDeck, random);
    // Open with at least one familiar silhouette on the introductory levels.
    if (level <= 2 && normals[0] > Kind::Fork)
        std::swap(normals[0], *std::find(normals.begin(), normals.end(), static_cast<Kind>(random(3))));
    Waves waves{};
    int usedNormal = 0, usedElite = 0;
    for (int i = 0; i < 3; ++i) {
        auto& w = waves[i];
        w.shape = shapes[i];
        w.reverse = random(2) != 0;
        const int nCount = counts[level][i];
        const int eCount = elites[level][i];
        const int normalSlots = kWaveSlots - eCount;
        for (int j = 0; j < normalSlots; ++j)
            w.slots[j] = normals[(usedNormal + j % nCount) % kNormalKinds];
        usedNormal += nCount;
        for (int j = 0; j < eCount; ++j)
            w.slots[normalSlots + j] = eliteDeck[(usedElite + j) % kEliteKinds];
        usedElite += eCount;
        Shuffle(w.slots, random);
    }
    return waves;
}

struct Drone {
    float x = 0, y = 0;
    bool alive = true;
    Kind kind = Kind::Scout;
    int hp = 1, maxHp = 1;
    int shield = 0;           // Aegis front barrier HP
    unsigned shieldAt = 0;    // Next Aegis shield recharge / pulse
    unsigned diveAt = 0;
    int lane = 0, destination = -1;
    unsigned phaseAt = 0;
    float echoX = 0, echoY = 0;
    // Elite independent attack state
    unsigned nextAttack = 0, warningAt = 0;
    float lock = 0, lock2 = 0;
    bool aiming = false, dualAim = false;
    float orbitAngle = 0;
    int orbitShots = 0;
};

struct Mine {
    bool on = false;
    float x = 0, y = 0;
    unsigned burstAt = 0;
};
constexpr float kBlast = 56;
constexpr unsigned kPhaseMs = 620;

inline int EliteHp(Kind kind, int level)
{
    if (!IsElite(kind)) return 1;
    const int base = kind == Kind::Aegis ? 4 : 3;
    return base + level / 2;
}

inline void EnterWave(std::array<Drone, kWaveSlots>& drones, const Wave& wave, int level = 0)
{
    int eliteIdx = 0;
    for (int i = 0; i < kWaveSlots; ++i) {
        auto& d = drones[i];
        d = {};
        d.kind = wave.slots[i];
        d.lane = i;
        d.maxHp = d.hp = EliteHp(d.kind, level);
        if (d.kind == Kind::Phaser) d.phaseAt = 1250 + 200 * i;
        if (IsElite(d.kind)) {
            d.nextAttack = 1400 + 650 * eliteIdx++;
            if (d.kind == Kind::Aegis) {
                d.shield = 2 + level / 2;
                d.shieldAt = 0;
            }
            if (d.kind == Kind::Vortex) {
                d.orbitShots = 3 + (level >= 3 ? 1 : 0);
            }
        }
    }
}

// Reserve a vacant lane before fading. Until a slot is freed, blink in place.
inline void Phase(std::array<Drone, kWaveSlots>& drones, int attacker, unsigned age)
{
    for (int i = 0; i < kWaveSlots; ++i) {
        auto& d = drones[i];
        if (!d.alive || d.kind != Kind::Phaser || age < d.phaseAt) continue;
        if (d.destination >= 0) {
            if (age < d.phaseAt + kPhaseMs) continue;
            d.lane = d.destination;
            d.destination = -1;
            d.phaseAt = age + 1620;
        } else if (i != attacker) {
            d.phaseAt = age;
            d.destination = d.lane;
            for (int dist = 1; dist < kWaveSlots && d.destination == d.lane; ++dist) {
                for (int candidate : {d.lane - dist, d.lane + dist}) {
                    if (candidate < 0 || candidate >= kWaveSlots) continue;
                    if (std::none_of(drones.begin(), drones.end(), [&](const Drone& other) {
                        return other.alive && (other.lane == candidate || other.destination == candidate);
                    })) { d.destination = candidate; break; }
                }
            }
        }
    }
}

inline void Place(const Wave& plan, int lane, float t, float drift, float& x, float& y)
{
    const float col = static_cast<float>(plan.reverse ? (kWaveSlots - 1) - lane : lane) - 3.5f;
    const float a = t * drift * 1.7f;
    x = kWidth / 2 + col * 102 + 62 * std::sin(a + (plan.shape == Shape::Wave ? col : 0.f));
    y = 132 + 16 * (std::min)(t, 8.f) - 54 * (std::max)(0.f, 1.f - t * 2);
    switch (plan.shape) {
    case Shape::Stagger: y += 44 * (lane % 2); break;
    case Shape::Wedge: y += 44 * (3.5f - std::fabs(col)); break;
    case Shape::Wave: y += 68 + 62 * std::sin(a + col); break;
    case Shape::Inverted: y += 44 * (std::fabs(col) - 0.5f); break;
    case Shape::Wings:
        x = kWidth / 2 + col * 86 + (col < 0 ? -1 : 1) * (66 + 30 * std::sin(a));
        y += 52 + (lane % 4 == 1 || lane % 4 == 2 ? 48 : 0) + (col < 0 ? -34 : 34) * std::sin(a);
        break;
    case Shape::Stairs: y += 22 * lane; break;
    }
}

} // namespace sector
