#pragma once

#include "Arcade.h"
#include "ArcadeInput.h"
#include "HintRules.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

// FERAL HORDE: Crimsonland-inspired fullscreen top-down arena shooter in a 920 x 630 design space.
// WASD moves the survivor, mouse aims (auto-fire). At the start of each round a slot machine
// rolls your Fallout weapon deterministically from (terminal formId, player Luck): re-entering
// the same terminal yields the same weapon unless player Luck changes.
// Survive timed tactical waves and eliminate every last ghoul to clear the terminal.
namespace horde {

using arcade::Point;

constexpr float kWidth = 920.0f;
constexpr float kHeight = 630.0f;
constexpr float kHudY = 40.0f;
constexpr float kPi = 3.14159265f;
constexpr arcade::Bounds kArena{22.0f, kHudY + 20.0f, kWidth - 22.0f, kHeight - 22.0f};

constexpr int kMaxHp = 3;
constexpr unsigned kSlotSpinMs = 1350;
constexpr unsigned kSlotMs = 1800;
constexpr unsigned kSafeMs = 850;
constexpr unsigned kTurboMs = 4200;
constexpr unsigned kPsychoMs = 5500;
constexpr unsigned kCryoMs = 3800;
constexpr unsigned kStealthMs = 3800;
constexpr unsigned kTurretMs = 7500;
constexpr unsigned kQuantumSpeedMs = 2600;
constexpr unsigned kEndMs = 2200;
constexpr float kPlayerSpeed = 206.0f;
constexpr float kPlayerRadius = 11.0f;
constexpr float kGlowingAuraRadius = 64.0f;
constexpr float kVolatileBlastRadius = 78.0f;
constexpr float kReaverBombRadius = 50.0f;
constexpr float kPuddleRadius = 42.0f;
constexpr unsigned kPuddleLifeMs = 4200;
constexpr unsigned kPuddleBurnMs = 360;

constexpr int kMaxPerkLevel = 5;
constexpr int kMaxPerkChoices = 4;
constexpr std::array<int, kMaxPerkLevel> kXpThresholds{{20, 55, 115, 200, 315}};
constexpr unsigned kPerkGuardMs = 250;
constexpr unsigned kConfirmMs = 160;
constexpr unsigned kDashDurationMs = 180;
constexpr unsigned kDashRamDurationMs = 235;
constexpr unsigned kDashCooldownMs = 3500;
constexpr float kDashSpeed = 680.0f;
constexpr int kDashRamDamage = 5;
constexpr unsigned kRegenIntervalMs = 20000;
constexpr float kCryoAuraRadius = 160.0f;
constexpr float kNuclearWinterRadius = 195.0f;
constexpr unsigned kNuclearWinterTickMs = 2000;
constexpr unsigned kMineIntervalMs = 4500;
constexpr std::size_t kMaxMines = 5;
constexpr float kMineRadius = 68.0f;
constexpr int kMineDamage = 4;
constexpr unsigned kMineArmMs = 300;
constexpr unsigned kEdeFireMs = 1000;
constexpr unsigned kBooneFireMs = 2500;
constexpr unsigned kTeslaCoilMs = 3000;
constexpr unsigned kForceFieldRechargeMs = 15000;
constexpr unsigned kEmpForceFieldRechargeMs = 11000;
constexpr float kEmpBlastRadius = 170.0f;
constexpr int kEmpBlastDamage = 4;
constexpr unsigned kCannibalSurgeMs = 3000;
constexpr unsigned kGhoulishSurgeMs = 5000;
constexpr int kCannibalThreshold = 25;
constexpr int kGhoulishThreshold = 15;
constexpr int kVictorMaxHp = 6;
constexpr float kVictorRadius = 15.0f;
constexpr float kVictorSpeed = 115.0f;
constexpr unsigned kVictorFireMs = 850;
constexpr int kVictorDamage = 3;
constexpr int kVictorMk2Damage = 5;
constexpr float kVictorMk2Splash = 58.0f;
constexpr unsigned kVictorSafeMs = 650;
constexpr unsigned kVictorRespawnMs = 12000;
constexpr unsigned kVictorMk2RespawnMs = 8000;
constexpr unsigned kVictorMk2ShieldRechargeMs = 12000;
constexpr std::size_t kBoomerStrikeCount = 5;
constexpr float kBoomerRadius = 115.0f;
constexpr int kBoomerDamage = 5;
constexpr unsigned kBoomerArtilleryIntervalMs = 10000;
constexpr float kBoomerArtilleryRadius = 145.0f;
constexpr int kBoomerArtilleryDamage = 6;

constexpr std::size_t kMaxGhouls = 40;
constexpr std::size_t kMaxBullets = 32;
constexpr std::size_t kMaxBeams = 10;
constexpr std::size_t kMaxBlasts = 10;
constexpr std::size_t kMaxBombs = 3;
constexpr std::size_t kMaxSpits = 4;
constexpr std::size_t kMaxPuddles = 4;
constexpr std::size_t kMaxPickups = 4;
constexpr std::size_t kMaxBlood = 32;
constexpr std::size_t kMaxTelegraphs = 8;
constexpr std::size_t kSparks = 28;

// Vanilla FalloutNV.esm 2D sound FormIDs (zero DLC required).
namespace sfx {
constexpr std::uint32_t kPistol10mm = 0x0012018Du;       // WPN10mmFire2D
constexpr std::uint32_t kCaravanShotgun = 0x0012018Fu;   // WPNShotgunCaravanFire2D
constexpr std::uint32_t kSmg9mm = 0x0012B87Eu;           // WPN9mmSMGFire2D
constexpr std::uint32_t kLaserRifle = 0x0002AFA4u;       // WPNRifleLaserFire2D
constexpr std::uint32_t kSniperRifle = 0x0003775Du;      // WPNRifleSniperFire2D
constexpr std::uint32_t kGrenadeRifle = 0x0012B880u;     // WPNGrenadeLauncherFire2D
constexpr std::uint32_t kPlasmaRifle = 0x00040F12u;      // WPNRiflePlasmaFire2D
constexpr std::uint32_t kMinigunLoop = 0x0003BDF1u;      // WPNMinigunSpinLPM
constexpr std::uint32_t kFlamerLoop = 0x00050F8Du;       // WPNFlamerFire2DLPM
constexpr std::uint32_t kMissileLauncher = 0x0003C943u;  // WPNMissileLauncherFire2D
constexpr std::uint32_t kGatlingLaserLoop = 0x0009B8DDu; // WPNGatlingLaserFireLPM
constexpr std::uint32_t kTeslaBeaton = 0x000E29A4u;      // WPNTeslaCannonFire2D
constexpr std::uint32_t kAntiMateriel = 0x00133079u;     // WPNRifleAntiMatFire2D
constexpr std::uint32_t kFatMan = 0x00036B98u;           // WPNFatManFire2D

constexpr std::uint32_t kGhoulDeath = 0x0006607Du;       // NPCFeralGhoulDeath
constexpr std::uint32_t kGhoulAttack = 0x00065711u;      // NPCFeralGhoulAttack
constexpr std::uint32_t kGhoulRadiate = 0x0009FA54u;     // NPCFeralGhoulRadiate
constexpr std::uint32_t kGeigerA = 0x000235BAu;          // UIPipBoyRadiationA
constexpr std::uint32_t kGeigerB = 0x000235BBu;          // UIPipBoyRadiationB
constexpr std::uint32_t kGeigerC = 0x000235BCu;          // UIPipBoyRadiationC

constexpr std::uint32_t kExploNuke = 0x0001BD60u;        // FXExplosionNukeSmall2D
constexpr std::uint32_t kExploPlasma = 0x0003C189u;      // FXExplosionGrenadePlasmaLow
constexpr std::uint32_t kPlasmaImpact = 0x00018619u;     // FXPlasmaImpactConc
constexpr std::uint32_t kExploFrag = 0x000361E9u;        // FXExplosionGrenadeFragLow
constexpr std::uint32_t kExploEmp = 0x0003A83Bu;         // FXExplosionGrenadeEMPLow
constexpr std::uint32_t kExploPulse = 0x000C7C47u;       // FXExplosionGrenadeConcussionPulse

constexpr std::uint32_t kStimpak = 0x000296B9u;          // NPCHumanUsingStimpak
constexpr std::uint32_t kJet = 0x0008C77Bu;              // NPCHumanUsingJet
constexpr std::uint32_t kWeaponUp = 0x0001D573u;         // UIItemGunsBigUp
constexpr std::uint32_t kTurretPlace = 0x00071F63u;      // UIPipBoyClampOn
constexpr std::uint32_t kStealthOn = 0x0002596Du;        // UIPipBoyLightOn
constexpr std::uint32_t kQuantumOn = 0x0001CB4Cu;        // UIPipBoyMode

constexpr std::uint32_t kSlotPull = 0x001489D3u;         // GAMESlotsPullLever
constexpr std::uint32_t kSlotWin = 0x001489D8u;          // GAMESlotsWinSmall
constexpr std::uint32_t kSlotJackpot = 0x001489DAu;      // GAMESlotsWinJackpot
}  // namespace sfx

enum class Weapon : std::size_t {
    Pistol,
    Shotgun,
    Smg,
    Laser,
    Sniper,
    GrenadeRifle,
    Plasma,
    Minigun,
    Flamer,
    MissileLauncher,
    GatlingLaser,
    TeslaBeaton,
    AntiMateriel,
    FatMan,
    Count
};
constexpr std::size_t kWeaponCount = static_cast<std::size_t>(Weapon::Count);

struct WeaponSpec {
    const char* name;
    const char* tag;
    unsigned fireMs;
    int pellets;
    int damage;
    float speed;
    float spread;
    float range;      // 0 = arena-wide.
    float splash;     // >0 = explosion radius.
    float knockback;
    float hitWidth;   // Projectile collision half-width.
    int pierce;       // 0 = stops on 1st ghoul, N = pierces N ghouls through (N+1 hits), -1 = pierces all.
    bool beam;        // Instant piercing laser beam.
    bool flame;       // Short-range piercing ember.
    bool sight;       // Long aiming sight line (Sniper / Anti-Materiel).
    std::uint32_t soundForm;
    bool loopSound;
};

constexpr std::array<WeaponSpec, kWeaponCount> kWeapons{{
    {"10MM PISTOL",      "SEMI-AUTO",    210, 1, 1,  680.0f, 0.038f,   0.0f,   0.0f, 10.0f,  4.0f,  0, false, false, false, sfx::kPistol10mm,       false},
    {"CARAVAN SHOTGUN",  "BUCKSHOT",     510, 5, 1,  600.0f, 0.340f, 285.0f,   0.0f, 22.0f,  4.0f,  0, false, false, false, sfx::kCaravanShotgun,   false},
    {"9MM SMG",          "RAPID FIRE",   105, 1, 1,  700.0f, 0.165f,   0.0f,   0.0f,  6.0f,  4.0f,  0, false, false, false, sfx::kSmg9mm,           false},
    {"LASER RIFLE",      "PIERCE BEAM",  475, 1, 2,    0.0f, 0.018f, 600.0f,   0.0f,  9.0f,  4.5f,  1, true,  false, false, sfx::kLaserRifle,       false},
    {"SNIPER RIFLE",     "2X PIERCE",    590, 1, 3, 1020.0f, 0.005f,   0.0f,   0.0f, 20.0f,  4.5f,  2, false, false, true,  sfx::kSniperRifle,      false},
    {"GRENADE RIFLE",    "FRAG LOB",     680, 1, 3,  470.0f, 0.050f, 390.0f,  82.0f, 26.0f,  6.5f,  0, false, false, false, sfx::kGrenadeRifle,     false},
    {"PLASMA RIFLE",     "SPLASH BOLT",  370, 1, 2,  510.0f, 0.048f,   0.0f,  64.0f, 16.0f,  6.0f,  0, false, false, false, sfx::kPlasmaRifle,      false},
    {"MINIGUN",          "BULLET HOSE",   68, 1, 1,  760.0f, 0.220f,   0.0f,   0.0f,  5.0f,  4.0f,  0, false, false, false, sfx::kMinigunLoop,      true },
    {"FLAMER",           "BURN CONE",     78, 2, 1,  360.0f, 0.320f, 215.0f,   0.0f,  3.5f,  9.5f, -1, false, true,  false, sfx::kFlamerLoop,       true },
    {"MISSILE LAUNCHER", "ROCKET",       960, 1, 5,  530.0f, 0.015f,   0.0f, 124.0f, 38.0f,  7.5f,  0, false, false, false, sfx::kMissileLauncher,  false},
    {"GATLING LASER",    "LASER HOSE",   115, 1, 2,  800.0f, 0.155f,   0.0f,   0.0f,  6.0f,  4.5f,  0, false, false, false, sfx::kGatlingLaserLoop, true },
    {"TESLA-BEATON",     "ARC SURGE",    740, 1, 3,    0.0f, 0.015f, 640.0f,  96.0f, 20.0f,  6.5f,  0, true,  false, false, sfx::kTeslaBeaton,      false},
    {"ANTI-MATERIEL",    "ALL PIERCE",  1240, 1, 9, 1100.0f, 0.003f,   0.0f,   0.0f, 40.0f, 12.0f, -1, false, false, true,  sfx::kAntiMateriel,     false},
    {"FAT MAN",          "MINI NUKE",   1180, 1, 8,  430.0f, 0.010f,   0.0f, 178.0f, 50.0f,  8.0f,  0, false, false, false, sfx::kFatMan,           false},
}};

constexpr const WeaponSpec& SpecOf(Weapon w)
{
    return kWeapons[static_cast<std::size_t>(w) % kWeaponCount];
}

constexpr bool IsAutomatic(Weapon w)
{
    return w == Weapon::Smg || w == Weapon::Minigun || w == Weapon::Flamer || w == Weapon::GatlingLaser;
}

struct Special {
    int endurance = 5;
    int agility = 5;
    int intelligence = 5;
};

// Weapon weights by Luck tier: 1-3, 4-5, 6-7, 8-9, 10.
// Order: Pistol, Shotgun, Smg, Laser, Sniper, GrenadeRifle, Plasma, Minigun, Flamer,
//        MissileLauncher, GatlingLaser, TeslaBeaton, AntiMateriel, FatMan.
constexpr std::array<std::array<int, kWeaponCount>, 5> kLuckWeaponWeights{{
    {40, 20, 16,  7,  5,  4,  3,  1,  1,  1,  0,  0,  1,  0},  // Luck 1-3
    {20, 20, 18, 11,  9,  7,  6,  3,  3,  2,  1,  0,  1,  0},  // Luck 4-5
    { 9, 14, 15, 13, 11,  9,  9,  7,  5,  4,  2,  1,  2,  1},  // Luck 6-7
    { 3,  7, 10, 12, 11, 10, 12, 10,  8,  7,  4,  3,  5,  3},  // Luck 8-9
    { 1,  3,  6,  9, 10,  9, 12, 12,  9,  9,  6,  5,  7,  6},  // Luck 10
}};

inline std::size_t LuckTier(int luck)
{
    const int clamped = std::clamp(luck, 1, 10);
    if (clamped <= 3) return 0;
    if (clamped <= 5) return 1;
    if (clamped <= 7) return 2;
    if (clamped <= 9) return 3;
    return 4;
}

// Deterministic weapon roll from (terminalFormId, playerLuck).
// Re-entering the same terminal gives the exact same weapon unless Luck changes.
inline Weapon RollWeapon(std::uint32_t formId, int luck, int forced = 0)
{
    if (forced >= 1 && forced <= static_cast<int>(kWeaponCount)) {
        return static_cast<Weapon>(forced - 1);
    }
    const int clampedLuck = std::clamp(luck, 1, 10);
    const auto& weights = kLuckWeaponWeights[LuckTier(clampedLuck)];
    const std::uint64_t salt = hints::kSaltHordeWeapon ^
                               (static_cast<std::uint64_t>(clampedLuck) * 0x9E3779B97F4A7C15ull);
    auto roll = hints::TerminalRandom(formId, salt);
    const auto index = hints::DrawWeighted(weights, roll);
    return index < kWeaponCount ? static_cast<Weapon>(index) : Weapon::Pistol;
}

// Luck-based pickup drop chance in permille (out of 1000).
// Purely driven by player Luck (and 2.5x for elite ghouls); no guaranteed every-N counter.
inline int PickupChancePermille(int luck, bool elite)
{
    const int clamped = std::clamp(luck, 1, 10);
    const int base = 16 + clamped * 7;  // Luck 1 = 2.3%, Luck 5 = 5.1%, Luck 10 = 8.6%
    return elite ? (base * 5) / 2 : base;
}

struct Skill {
    int waveCount;          // Number of timed waves before final cleanup.
    unsigned wavePeriodMs;  // Interval between wave triggers.
    int baseWaveSize;       // Ghouls in wave 1.
    int waveGrowth;         // Additional ghouls added per wave.
    std::size_t maxActive;  // Maximum simultaneous alive ghouls on screen.
    unsigned trickleMs;     // Background trickle spawn cadence while waves are active.
    float speedScale;       // Global enemy speed multiplier.
    // Roster weights (remaining % defaults to Feral).
    int runnerPct;
    int flankerPct;
    int leaperPct;
    int glowingPct;
    int volatilePct;
    int spitterPct;
    int armoredPct;
    int reaverPct;
    int matriarchPct;
    int gargantuaPct;
};

constexpr std::array<Skill, 5> kSkills{{
    // Very Easy: 3 waves (~28s spawn), gentle density, basic roster + flanker/glowing.
    {3,  9200,  7, 3, 16, 2200, 0.88f, 14,  8,  8,  6,  0,  0,  0,  0,  0,  0},
    // Easy: 4 waves (~38s spawn), introduces Volatile, Spitter, Armored.
    {4,  9500,  9, 4, 22, 1850, 0.96f, 14, 10, 10,  8,  7,  6,  5,  0,  0,  0},
    // Average: 5 waves (~49s spawn), full roster including Reaver, Matriarch, Gargantua.
    {5,  9800, 11, 4, 28, 1550, 1.05f, 13, 11, 10,  9,  8,  8,  7,  6,  4,  4},
    // Hard: 6 waves (~60s spawn), relentless pressure & heavy elites.
    {6, 10000, 13, 5, 34, 1300, 1.15f, 12, 12, 11,  9,  9,  9,  9,  8,  6,  6},
    // Very Hard: 7 waves (~70s spawn), true Crimsonland meat-grinder.
    {7, 10000, 15, 5, 40, 1100, 1.25f, 11, 13, 12,  9,  9, 10, 10,  9,  7,  7},
}};

enum class GhoulKind : unsigned char {
    Feral,
    Runner,
    Flanker,    // Arcs ahead of the player to cut off circular kiting.
    Leaper,     // Telegraphed straight-line lunge.
    Glowing,    // Radiation slow aura.
    Volatile,   // Primed suicide bomber (damages nearby ghouls too).
    Spitter,    // Mid-range acid spit leaving temporary toxic puddles.
    Armored,    // Heavily armored trooper ghoul, high knockback resistance.
    Reaver,     // Heavy rad-bomber throwing delayed-fuse bombs.
    Matriarch,  // Slow broodmother periodically spawning Swarmers.
    Swarmer,    // Tiny fast minion spawned by Matriarch (never drops pickups).
    Gargantua   // Huge 2-HP brute boss.
};

inline bool IsElite(GhoulKind kind)
{
    return kind == GhoulKind::Armored || kind == GhoulKind::Reaver ||
           kind == GhoulKind::Matriarch || kind == GhoulKind::Gargantua;
}

inline int GhoulXp(GhoulKind kind)
{
    switch (kind) {
    case GhoulKind::Swarmer:   return 0;
    case GhoulKind::Feral:
    case GhoulKind::Runner:
    case GhoulKind::Flanker:   return 1;
    case GhoulKind::Leaper:
    case GhoulKind::Glowing:
    case GhoulKind::Volatile:
    case GhoulKind::Spitter:   return 2;
    case GhoulKind::Armored:
    case GhoulKind::Reaver:    return 3;
    case GhoulKind::Matriarch:
    case GhoulKind::Gargantua: return 4;
    }
    return 1;
}

enum class Perk : std::size_t {
    TravelLight,
    JetDash,
    RadChild,
    RapidReload,
    Finesse,
    BloodyMess,
    PiercingStrike,
    StoppingPower,
    EdeMyLove,
    BooneOverwatch,
    TeslaCoil,
    Toughness,
    ForceField,
    ChemResistant,
    Cannibal,
    FickleLuck,
    Victor,
    Boomers,
    // New base perks
    CryoAura,
    Commando,
    MineLayer,
    // Tier II upgrades
    RammingDash,
    MonocyteBreeder,
    HairTrigger,
    BoomerArtillery,
    // Synergies
    ArcLink,
    Mk2Os,
    Spotter,
    ShrapnelChain,
    MineDash,
    DemolitionExpert,
    NuclearWinter,
    Ghoulish,
    SuperSlam,
    EmpCapacitor,
    BulletStorm,
    Count
};
constexpr std::size_t kPerkCount = static_cast<std::size_t>(Perk::Count);
static_assert(kPerkCount <= 64, "Perk mask is 64-bit.");

enum class PerkTier : unsigned char { Base, Tier2, Synergy };

struct PerkSpec {
    const char* name;
    const char* line1;
    const char* line2;
    unsigned accentRgb;
    PerkTier tier;
    Perk req1;
    Perk req2;
};

constexpr std::array<PerkSpec, kPerkCount> kPerks{{
    {"TRAVEL LIGHT",    "+15% MOVE SPEED",    "-25% SLOW PENALTY",  0xFF9F43u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"JET DASH",        "SPACE / RMB / RB",   "DASH + I-FRAMES",    0xFF9F43u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"RAD CHILD",       "NO ACID PUDDLE DMG", "-50% RAD SLOW",      0x4EFFB6u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"RAPID RELOAD",    "+20% FIRE RATE",     "FASTER TRIGGER",     0xFFC961u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"FINESSE",         "15% CRIT CHANCE",    "2X SHOT DAMAGE",     0xFFC961u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"BLOODY MESS",     "KILLS BURST 50PX",   "2 AOE DAMAGE",       0xFF796Cu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"PIERCING STRIKE", "+1 BULLET PIERCE",   "+25% SPLASH RAD",    0xFFC961u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"STOPPING POWER",  "+50% KNOCKBACK",     "SHREDS RESIST",      0xFFC961u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"ED-E MY LOVE",    "EYEBOT COMPANION",   "ZAPS GHOULS 1.0S",   0x65DFFFu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"BOONE OVERWATCH", "SNIPER SUPPORT",     "6 DMG TOP THREAT",   0x65DFFFu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"TESLA COIL",      "SHOCK ARC (3.0S)",   "3 TARGETS / 2 DMG",  0x65DFFFu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"TOUGHNESS",       "+1 MAX HP & HEAL",   "+250MS I-FRAMES",    0x4EFFB6u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"FORCE FIELD",     "ENERGY SHIELD",      "RECHARGES IN 15S",   0x65DFFFu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"CHEM RESISTANT",  "+50% BUFF & DROP",   "PICKUP MAGNET",      0x4EFFB6u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"CANNIBAL",        "25 KILLS: +1 HP",    "FULL HP: 3S SURGE",  0xFF796Cu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"FICKLE LUCK",     "REROLL WEAPON",      "NEW RANDOM GUN",     0xFFC961u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"VICTOR",          "SECURITRON 6 HP",    "AGGRO / 3 DMG",      0xFF9F43u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"BOOMERS",         "5 AIRSTRIKES NOW",   "5 AOE DMG EACH",     0xFF796Cu, PerkTier::Base,    Perk::Count,          Perk::Count},
    // New base perks
    {"CRYO AURA",       "160PX COLD FIELD",   "-30% GHOUL SPEED",   0x65DFFFu, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"COMMANDO",        "+1 AUTO GUN DMG",    "SMG/MINI/FLM/GAT",   0xFFC961u, PerkTier::Base,    Perk::Count,          Perk::Count},
    {"MAD BOMBER",      "DROP MINES (4.5S)",  "4 AOE DMG / MAX 5",  0xFF9F43u, PerkTier::Base,    Perk::Count,          Perk::Count},
    // Tier II upgrades
    {"CROWD BREAKER",   "LONGER DASH+IFRM",   "5 DMG THRU GHOULS",  0xFF9F43u, PerkTier::Tier2,   Perk::JetDash,        Perk::Count},
    {"MONOCYTE",        "+1 MAX HP & HEAL",   "+1 HP EVERY 20S",    0x4EFFB6u, PerkTier::Tier2,   Perk::Toughness,      Perk::Count},
    {"HAIR TRIGGER",    "+20% FIRE RATE II",  "STACKS W/ RELOAD",   0xFFC961u, PerkTier::Tier2,   Perk::RapidReload,    Perk::Count},
    {"ARTILLERY",       "STRIKE EVERY 10S",   "WIDE BLAST 6 DMG",   0xFF796Cu, PerkTier::Tier2,   Perk::Boomers,        Perk::Count},
    // Synergies
    {"ARC LINK",        "TESLA VIA ED-E",     "+2 TGT / 3 DMG",     0x65DFFFu, PerkTier::Synergy, Perk::EdeMyLove,      Perk::TeslaCoil},
    {"MK II OS",        "VICTOR SHIELD+8S",   "5 DMG ROCKET AOE",   0xFF9F43u, PerkTier::Synergy, Perk::Victor,         Perk::ForceField},
    {"SPOTTER",         "BOONE 10DMG PIERCE", "+10% CRIT CHANCE",   0xFFC961u, PerkTier::Synergy, Perk::BooneOverwatch, Perk::Finesse},
    {"SHRAPNEL CHAIN",  "72PX / 3 AOE DMG",   "CHAINS ON KILL",     0xFF796Cu, PerkTier::Synergy, Perk::BloodyMess,     Perk::PiercingStrike},
    {"MINE DASH",       "EACH DASH DROPS",    "FREE ARMED MINE",    0xFF9F43u, PerkTier::Synergy, Perk::JetDash,        Perk::MineLayer},
    {"DEMO EXPERT",     "MINES 6 DMG +35%R",  "STRIKES DROP MINE",  0xFF796Cu, PerkTier::Synergy, Perk::MineLayer,      Perk::Boomers},
    {"NUCLEAR WINTER",  "195PX SLOW AURA",    "1 DMG EVERY 2.0S",   0x4EFFB6u, PerkTier::Synergy, Perk::CryoAura,       Perk::RadChild},
    {"GHOULISH",        "15 KILLS: +1 HP",    "5S SURGE + SPEED",   0xFF796Cu, PerkTier::Synergy, Perk::Cannibal,       Perk::Toughness},
    {"SUPER SLAM",      "CRITS BLAST 65PX",   "2 DMG + STAGGER",    0xFFC961u, PerkTier::Synergy, Perk::StoppingPower,  Perk::Finesse},
    {"EMP CAPACITOR",   "SHIELD BREAK: EMP",  "4 DMG / 11S RECHG",  0x65DFFFu, PerkTier::Synergy, Perk::ForceField,     Perk::TeslaCoil},
    {"BULLET STORM",    "4TH SHOT: +1 BUL",   "-25% GUN SPREAD",    0xFFC961u, PerkTier::Synergy, Perk::RapidReload,    Perk::Commando},
}};

constexpr const PerkSpec& SpecOf(Perk p)
{
    return kPerks[static_cast<std::size_t>(p) % kPerkCount];
}

// Drawing and picking use the same animated rectangle, including the number tab.
struct PerkCard {
    float x, y, w, h;
    bool Contains(Point p) const {
        return (std::abs(p.x-x) <= w/2 && std::abs(p.y-y) <= h/2) ||
               (std::abs(p.x-x) <= 21 && std::abs(p.y-y+h/2) <= 15);
    }
};

using CardLift = std::array<float, kMaxPerkChoices>;
inline PerkCard CardLayout(int i, int count, float lift, unsigned age)
{
    // Stagger the deal within the existing 250 ms input guard.
    const float t = std::clamp((static_cast<float>(age) - 24*i)/170.f, 0.f, 1.f);
    const float slide = 32*(1-t)*(1-t)*(1-t);
    const float y = std::round(338 + slide - 12*lift);
    return count == 4 ? PerkCard{124.f + 224*i, y, 212, 344}
                      : PerkCard{172.f + 288*i, y, 266, 344};
}

inline int PerkCardAt(Point p, int cardCount = 3, const CardLift& lift = {}, unsigned age = kPerkGuardMs)
{
    const int n = std::clamp(cardCount, 3, kMaxPerkChoices);
    for (int i = 0; i < n; ++i) {
        if (CardLayout(i,n,lift[i],age).Contains(p)) return i;
    }
    return -1;
}

enum class SpawnPattern : unsigned char {
    FourCorners,     // Simultaneous pressure from all 4 corners.
    CornerCarousel,  // Rotating clockwise corner bursts.
    PincerRows,      // Long rows from top & bottom (or left & right) simultaneously.
    WallRush,        // Dense advancing wall from one side + fast flankers opposite.
    PerimeterRing,   // 360-degree encirclement around the whole arena.
    ElitePhalanx     // Heavy elite vanguard from 1-2 edges with escort.
};

struct SpawnTelegraph {
    bool on = false;
    float x = 0;
    float y = 0;
    unsigned born = 0;
    unsigned duration = 680;
    unsigned rgb = 0;
};

struct Ghoul {
    bool alive = false;
    GhoulKind kind = GhoulKind::Feral;
    float x = 0;
    float y = 0;
    float vx = 0;
    float vy = 0;
    float angle = 0;
    float speed = 0;
    float radius = 12.0f;
    int hp = 1;
    int maxHp = 1;
    int contactDamage = 1;
    float knockResist = 1.0f;  // 1.0 = normal, lower = heavier.
    unsigned hitAt = 0;
    float stride = 0;
    // Behavior state:
    //   Leaper:    0=chase, 1=windup (telegraph), 2=leaping, 3=recover
    //   Volatile:  0=chase, 1=primed/swelling to explode
    //   Reaver:    0=chase, 1=throwing windup
    //   Spitter:   0=chase/strafe, 1=spit windup
    //   Matriarch: 0=chase, 1=summon windup
    unsigned char state = 0;
    unsigned stateAt = 0;
    unsigned stateEnd = 0;
    unsigned actionAt = 0;  // Next time special attack/summon may start.
    float aimX = 1.0f;      // Locked lunge direction for Leaper.
    float aimY = 0.0f;
    float flankSign = 1.0f; // +1 or -1 arc side for Flanker.
    float wanderAngle = 0.0f;
    int teslaTicks = 0;     // Remaining Tesla-Beaton shock DoT ticks.
    unsigned teslaNextAt = 0;
};

struct Bullet {
    bool on = false;
    float x = 0;
    float y = 0;
    float dx = 0;
    float dy = 0;
    float traveled = 0;
    float maxRange = 0;
    float splash = 0;
    float knockback = 0;
    float hitWidth = 4.0f;
    int damage = 1;
    int pierceLeft = 0;  // 0 = stops on hit, >0 = remaining pierces, -1 = infinite.
    std::uint64_t hitMask = 0;
    bool flame = false;
    bool plasma = false;
    bool nuke = false;
    bool sniper = false;
    bool amr = false;
    bool grenade = false;
    bool missile = false;
    bool gatling = false;
    bool psycho = false;
    bool turret = false;
    bool crit = false;
};

struct LaserFlash {
    bool on = false;
    float x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    unsigned at = 0;
    bool psycho = false;
    bool tesla = false;
    bool ede = false;
    bool boone = false;
    bool victor = false;
};

struct Blast {
    bool on = false;
    float x = 0, y = 0, radius = 0;
    unsigned at = 0;
    unsigned duration = 280;
    unsigned rgb = 0;
};

// Reaver's thrown radioactive bomb: flies to (tx, ty), then arms on the ground with a
// visible radius indicator before exploding.
struct ReaverBomb {
    bool on = false;
    float sx = 0, sy = 0;
    float tx = 0, ty = 0;
    float radius = kReaverBombRadius;
    unsigned born = 0;
    unsigned landAt = 0;
    unsigned detonateAt = 0;
};

// Spitter's mid-range acid glob: flies to (tx, ty) and creates a radioactive puddle.
struct AcidSpit {
    bool on = false;
    float x = 0, y = 0;
    float vx = 0, vy = 0;
    float tx = 0, ty = 0;
    unsigned born = 0;
    unsigned landAt = 0;
};

// Temporary toxic/radioactive puddle left by Spitter.
struct RadPuddle {
    bool on = false;
    float x = 0, y = 0;
    float radius = kPuddleRadius;
    unsigned born = 0;
    unsigned until = 0;
};

// Directional blood / radioactive droplets sprayed out the back of a hit ghoul.
struct BloodDrop {
    bool on = false;
    float x = 0;
    float y = 0;
    float vx = 0;
    float vy = 0;
    float size = 3.0f;
    unsigned born = 0;
    unsigned life = 0;
    unsigned rgb = 0xDC2626;
};

enum class PickupKind : unsigned char {
    Stimpak,
    Turbo,
    Pulse,
    Psycho,
    Cryo,
    WeaponDrop,
    Turret,
    StealthBoy,
    Quantum
};

struct Pickup {
    bool on = false;
    PickupKind kind = PickupKind::Stimpak;
    float x = 0;
    float y = 0;
    unsigned born = 0;
};

struct Turret {
    bool on = false;
    float x = 0;
    float y = 0;
    float facing = 0;
    unsigned until = 0;
    unsigned nextShot = 0;
    unsigned flashAt = 0;
};

struct VictorState {
    bool alive = false;
    float x = 0;
    float y = 0;
    float facing = 0;
    int hp = 0;
    int maxHp = kVictorMaxHp;
    int shield = 0;
    unsigned shieldRechargeAt = 0;
    unsigned safeUntil = 0;
    unsigned nextShot = 0;
    unsigned flashAt = 0;
    unsigned hitAt = 0;
    unsigned respawnAt = 0;
};

struct Airstrike {
    bool on = false;
    float x = 0;
    float y = 0;
    float radius = kBoomerRadius;
    int damage = kBoomerDamage;
    bool dropMine = false;
    unsigned born = 0;
    unsigned detonateAt = 0;
};

struct Mine {
    bool on = false;
    float x = 0;
    float y = 0;
    unsigned born = 0;
    unsigned armAt = 0;
};

struct Events {
    bool lock = false;           // Slot machine locked onto weapon.
    bool waveStart = false;      // New wave triggered.
    bool shot = false;
    bool turretShot = false;
    bool hitGhoul = false;
    bool kill = false;
    bool hit = false;            // Player took damage.
    bool shieldBreak = false;    // Quantum shield absorbed a hit.
    bool telegraph = false;      // Leaper windup, Reaver throw, Spitter spit, or Matriarch summon.
    bool geiger = false;         // Player inside Glowing One aura or toxic puddle.
    bool blast = false;          // Any explosion.
    bool nukeBlast = false;
    bool plasmaBlast = false;
    bool fragBlast = false;
    bool missileBlast = false;
    bool teslaBlast = false;
    bool pulseBlast = false;
    bool reaverBlast = false;
    bool volatileBlast = false;
    bool boomerBlast = false;
    bool mineBlast = false;
    bool empBlast = false;
    bool regenHeal = false;
    bool dashHit = false;
    bool pickup = false;
    PickupKind pickupKind = PickupKind::Stimpak;
    bool weaponChanged = false;
    bool levelUp = false;
    bool perkPicked = false;
    bool dash = false;
    bool edeShot = false;
    bool booneShot = false;
    bool teslaCoil = false;
    bool victorShot = false;
    bool victorHit = false;
    bool victorDown = false;
    bool over = false;
};

struct Game {
    Skill skill{};
    int level = 0;
    int luck = 5;
    Special special{};
    Weapon weapon = Weapon::Pistol;
    bool locked = false;
    unsigned now = 0;
    unsigned start = 0;
    unsigned overAt = 0;
    unsigned nextShot = 0;
    unsigned nextSpawn = 0;      // Background trickle spawn timer.
    unsigned nextWaveAt = 0;     // Next wave trigger timestamp (elapsed ms).
    unsigned nextBurstAt = 0;    // Next sub-burst spawn within the active wave.
    int wavesSpawned = 0;        // Waves triggered so far (0..skill.waveCount).
    int wavePending = 0;         // Remaining ghouls queued in the current wave.
    int waveTotal = 0;           // Initial size of the current wave (for formation spacing).
    int waveBurstIdx = 0;        // Sub-index within the current wave's formation.
    SpawnPattern wavePattern = SpawnPattern::FourCorners;
    int waveParam = 0;           // Edge/orientation parameter for the current wave pattern.
    bool cleanupAnnounced = false;
    unsigned safeUntil = 0;
    unsigned turboUntil = 0;
    unsigned psychoUntil = 0;
    unsigned cryoUntil = 0;
    unsigned stealthUntil = 0;
    unsigned quantumSpeedUntil = 0;
    unsigned surgeUntil = 0;
    unsigned puddleStayMs = 0;
    unsigned flashAt = 0;
    unsigned shakeUntil = 0;
    float shakeMag = 0;
    int baseMaxHp = kMaxHp;
    int hp = kMaxHp;
    int maxHp = kMaxHp;
    int shield = 0;  // 0 or 1 (Nuka-Quantum or Force Field overshield).
    bool radSlowed = false;
    bool inPuddle = false;
    int kills = 0;
    int spawned = 0;
    int xp = 0;
    int perkLevel = 0;           // 0..kMaxPerkLevel
    std::uint64_t perkMask = 0;
    bool perkPicker = false;
    unsigned perkOpenedAt = 0;   // Real clock g.now when picker opened.
    int perkSelected = 1;        // 0..perkChoiceCount-1
    CardLift perkLift{};
    bool perkConfirming = false;
    unsigned perkConfirmedAt = 0;
    int perkChoiceCount = 3;     // 3 normally, 4 with Intelligence 8+
    std::array<Perk, kMaxPerkChoices> perkChoices{Perk::TravelLight, Perk::RapidReload, Perk::Toughness, Perk::Finesse};
    // Perk active/companion runtime state.
    unsigned dashUntil = 0;
    unsigned dashReadyAt = 0;
    float dashDirX = 1.0f;
    float dashDirY = 0.0f;
    std::uint64_t dashHitMask = 0;
    Point ede{kWidth / 2.0f - 36.0f, (kHudY + kHeight) * 0.5f};
    float edeFacing = 0.0f;
    unsigned edeNextShot = 0;
    unsigned edeFlashAt = 0;
    unsigned booneNextShot = 0;
    unsigned teslaNextAt = 0;
    unsigned shieldRechargeAt = 0;
    unsigned nextRegenAt = 0;
    unsigned nextMineAt = 0;
    unsigned nextNuclearTickAt = 0;
    unsigned nextArtilleryAt = 0;
    int shotCounter = 0;
    int cannibalKills = 0;
    int winner = 0;  // 1 = player won, 2 = overrun.
    unsigned bannerUntil = 0;
    unsigned bannerRgb = 0;
    const char* bannerText = nullptr;
    Point player{kWidth / 2.0f, (kHudY + kHeight) * 0.5f};
    Point aim{kWidth / 2.0f + 100.0f, (kHudY + kHeight) * 0.5f};
    float facing = 0.0f;
    float walkPhase = 0.0f;
    std::array<Ghoul, kMaxGhouls> ghouls{};
    std::array<Bullet, kMaxBullets> bullets{};
    std::array<LaserFlash, kMaxBeams> beams{};
    std::array<Blast, kMaxBlasts> blasts{};
    std::array<ReaverBomb, kMaxBombs> bombs{};
    std::array<AcidSpit, kMaxSpits> spits{};
    std::array<RadPuddle, kMaxPuddles> puddles{};
    std::array<Pickup, kMaxPickups> pickups{};
    std::array<SpawnTelegraph, kMaxTelegraphs> telegraphs{};
    Turret turret{};
    VictorState victor{};
    std::array<Airstrike, kBoomerStrikeCount + 1> airstrikes{};
    std::array<Mine, kMaxMines> mines{};
    std::array<BloodDrop, kMaxBlood> blood{};
    std::size_t nextBlood = 0;
    arcade::Sparks<kSparks> sparks{};
};

inline bool HasPerk(const Game& g, Perk p)
{
    return (g.perkMask & (1ull << static_cast<std::size_t>(p))) != 0;
}

inline int ActiveGhoulCount(const Game& g)
{
    int count = 0;
    for (const auto& gh : g.ghouls) {
        if (gh.alive) ++count;
    }
    return count;
}

inline std::size_t ActiveBombCount(const Game& g)
{
    std::size_t count = 0;
    for (const auto& b : g.bombs) {
        if (b.on) ++count;
    }
    return count;
}

inline std::size_t ActiveSpitCount(const Game& g)
{
    std::size_t count = 0;
    for (const auto& s : g.spits) {
        if (s.on) ++count;
    }
    return count;
}

inline Game Start(unsigned now, int level, std::uint32_t formId, int luck, int forcedWeapon = 0,
                  Special special = {})
{
    Game g{};
    g.start = g.now = now;
    g.level = std::clamp(level, 0, 4);
    g.skill = kSkills[static_cast<std::size_t>(g.level)];
    g.luck = std::clamp(luck, 1, 10);
    g.special = special;
    g.baseMaxHp = kMaxHp + (special.endurance >= 8 ? 1 : 0);
    g.hp = g.maxHp = g.baseMaxHp;
    g.perkChoiceCount = (special.intelligence >= 8) ? 4 : 3;
    g.weapon = RollWeapon(formId, g.luck, forcedWeapon);
    g.nextShot = kSlotMs + 160;
    g.nextWaveAt = kSlotMs + 250;
    g.nextSpawn = kSlotMs + 1600;
    return g;
}

inline bool Finished(const Game& g)
{
    return g.winner && g.now - g.overAt >= kEndMs;
}

inline void SetBanner(Game& g, const char* text, unsigned rgb, unsigned elapsed, unsigned ms = 1600u)
{
    g.bannerText = text;
    g.bannerRgb = rgb;
    g.bannerUntil = elapsed + ms;
}

inline void AddBlast(Game& g, float x, float y, float radius, unsigned elapsed, unsigned duration, unsigned rgb)
{
    for (auto& b : g.blasts) {
        if (!b.on) {
            b = {true, x, y, radius, elapsed, duration, rgb};
            return;
        }
    }
    g.blasts[0] = {true, x, y, radius, elapsed, duration, rgb};
}

inline void AddTelegraph(Game& g, float x, float y, unsigned elapsed, unsigned rgb = 0xFF796Cu)
{
    for (auto& t : g.telegraphs) {
        if (!t.on) {
            t = {true, x, y, elapsed, 750u, rgb};
            return;
        }
    }
    g.telegraphs[0] = {true, x, y, elapsed, 750u, rgb};
}

inline void AddPuddle(Game& g, float x, float y, unsigned elapsed)
{
    RadPuddle* slot = &g.puddles[0];
    unsigned oldest = slot->until;
    for (auto& p : g.puddles) {
        if (!p.on) {
            slot = &p;
            break;
        }
        if (p.until < oldest) {
            oldest = p.until;
            slot = &p;
        }
    }
    *slot = {true, std::clamp(x, 36.0f, kWidth - 36.0f), std::clamp(y, kHudY + 36.0f, kHeight - 36.0f),
             kPuddleRadius, elapsed, elapsed + kPuddleLifeMs};
}

inline void CheckVictory(Game& g)
{
    if (!g.winner && g.wavesSpawned >= g.skill.waveCount && g.wavePending <= 0 && ActiveGhoulCount(g) == 0) {
        g.winner = 1;
    }
}

inline void AddBeam(Game& g, float x1, float y1, float x2, float y2, unsigned elapsed,
                    bool psycho = false, bool tesla = false, bool ede = false, bool boone = false,
                    bool victor = false)
{
    for (auto& bf : g.beams) {
        if (!bf.on) {
            bf = {true, x1, y1, x2, y2, elapsed, psycho, tesla, ede, boone, victor};
            return;
        }
    }
    g.beams[0] = {true, x1, y1, x2, y2, elapsed, psycho, tesla, ede, boone, victor};
}

inline void AddMine(Game& g, float x, float y, unsigned elapsed)
{
    Mine* slot = &g.mines[0];
    unsigned oldest = slot->born;
    for (auto& m : g.mines) {
        if (!m.on) {
            slot = &m;
            break;
        }
        if (m.born < oldest) {
            oldest = m.born;
            slot = &m;
        }
    }
    *slot = {true, std::clamp(x, 28.0f, kWidth - 28.0f),
             std::clamp(y, kHudY + 28.0f, kHeight - 28.0f), elapsed, elapsed + kMineArmMs};
}

inline bool IsPerkEligible(const Game& g, Perk pk)
{
    if (HasPerk(g, pk)) return false;
    const auto& spec = SpecOf(pk);
    if (spec.req1 != Perk::Count && !HasPerk(g, spec.req1)) return false;
    if (spec.req2 != Perk::Count && !HasPerk(g, spec.req2)) return false;
    if (pk == Perk::Commando && !IsAutomatic(g.weapon)) return false;
    return true;
}

inline int PerkWeight(Perk pk)
{
    switch (SpecOf(pk).tier) {
    case PerkTier::Tier2:   return 5;
    case PerkTier::Synergy: return 6;
    case PerkTier::Base:
    default:                return 2;
    }
}

template <class Random>
void OpenPerkPicker(Game& g, Events& events, Random& random)
{
    if (g.perkPicker || g.winner || g.perkLevel >= kMaxPerkLevel) return;
    const int want = std::clamp(g.perkChoiceCount, 3, kMaxPerkChoices);
    std::array<Perk, kPerkCount> pool{};
    std::array<int, kPerkCount> weights{};
    std::size_t n = 0;
    for (std::size_t i = 0; i < kPerkCount; ++i) {
        const auto pk = static_cast<Perk>(i);
        if (IsPerkEligible(g, pk)) {
            pool[n] = pk;
            weights[n] = PerkWeight(pk);
            ++n;
        }
    }
    if (static_cast<int>(n) < want) return;
    for (int i = 0; i < want; ++i) {
        int totalW = 0;
        for (std::size_t j = static_cast<std::size_t>(i); j < n; ++j) totalW += weights[j];
        int r = totalW > 0 ? static_cast<int>(random(static_cast<std::size_t>(totalW))) : 0;
        std::size_t pick = static_cast<std::size_t>(i);
        for (std::size_t j = static_cast<std::size_t>(i); j < n; ++j) {
            if (r < weights[j]) { pick = j; break; }
            r -= weights[j];
        }
        std::swap(pool[static_cast<std::size_t>(i)], pool[pick]);
        std::swap(weights[static_cast<std::size_t>(i)], weights[pick]);
        g.perkChoices[static_cast<std::size_t>(i)] = pool[static_cast<std::size_t>(i)];
    }
    ++g.perkLevel;
    g.perkPicker = true;
    g.perkConfirming = false;
    g.perkOpenedAt = g.now;
    g.perkSelected = want >= 4 ? 0 : 1;
    g.perkLift = {};
    g.perkLift[g.perkSelected] = 1.f;
    events.levelUp = true;
}

template <class Random>
void AwardXp(Game& g, GhoulKind kind, unsigned elapsed, Events& events, Random& random)
{
    if (g.winner) return;
    const int gain = GhoulXp(kind);
    if (gain > 0) g.xp += gain;
    if (HasPerk(g, Perk::Cannibal)) {
        const int thresh = HasPerk(g, Perk::Ghoulish) ? kGhoulishThreshold : kCannibalThreshold;
        ++g.cannibalKills;
        if (g.cannibalKills >= thresh) {
            g.cannibalKills = 0;
            if (g.hp < g.maxHp) {
                ++g.hp;
                SetBanner(g, HasPerk(g, Perk::Ghoulish) ? "GHOULISH +1 HP" : "CANNIBAL +1 HP", 0x4EFFB6u, elapsed, 1300u);
            } else {
                const unsigned dur = HasPerk(g, Perk::Ghoulish) ? kGhoulishSurgeMs : kCannibalSurgeMs;
                g.surgeUntil = (std::max)(g.surgeUntil, elapsed + dur);
                SetBanner(g, "BLOOD SURGE!", 0xFF796Cu, elapsed, 1300u);
            }
        }
    }
    if (!g.perkPicker && g.perkLevel < kMaxPerkLevel &&
        g.xp >= kXpThresholds[static_cast<std::size_t>(g.perkLevel)]) {
        OpenPerkPicker(g, events, random);
    }
}

// Lock the first valid input, including a direct number key that differs
// from the highlighted card. The combat clock stays frozen for the flash.
inline bool ConfirmPerk(Game& g, int choice)
{
    if (!g.perkPicker || g.perkConfirming || g.now-g.perkOpenedAt < kPerkGuardMs ||
        choice < 0 || choice >= std::clamp(g.perkChoiceCount,3,kMaxPerkChoices)) return false;
    g.perkSelected = choice;
    g.perkConfirming = true;
    g.perkConfirmedAt = g.now;
    return true;
}

template <class Random>
bool PickPerk(Game& g, int choiceIndex, Events& events, Random& random)
{
    const int count = std::clamp(g.perkChoiceCount, 3, kMaxPerkChoices);
    if (!g.perkPicker || choiceIndex < 0 || choiceIndex >= count) return false;
    const Perk chosen = g.perkChoices[static_cast<std::size_t>(choiceIndex)];
    const unsigned elapsed = g.now - g.start;
    g.perkMask |= (1ull << static_cast<std::size_t>(chosen));
    g.perkPicker = false;
    g.perkConfirming = false;
    events.perkPicked = true;

    switch (chosen) {
    case Perk::Toughness:
        g.maxHp = g.baseMaxHp + 1 + (HasPerk(g, Perk::MonocyteBreeder) ? 1 : 0);
        g.hp = (std::min)(g.maxHp, g.hp + 1);
        break;
    case Perk::MonocyteBreeder:
        g.maxHp = g.baseMaxHp + (HasPerk(g, Perk::Toughness) ? 1 : 0) + 1;
        g.hp = (std::min)(g.maxHp, g.hp + 1);
        g.nextRegenAt = elapsed + kRegenIntervalMs;
        break;
    case Perk::ForceField:
        g.shield = 1;
        g.shieldRechargeAt = elapsed + (HasPerk(g, Perk::EmpCapacitor) ? kEmpForceFieldRechargeMs : kForceFieldRechargeMs);
        AddBlast(g, g.player.x, g.player.y, 44.0f, elapsed, 220u, 0x65DFFFu);
        break;
    case Perk::EmpCapacitor:
        if (g.shield == 0) {
            g.shieldRechargeAt = (std::min)(g.shieldRechargeAt, elapsed + kEmpForceFieldRechargeMs);
        }
        break;
    case Perk::EdeMyLove:
        g.ede = arcade::Clamp({g.player.x - 34.0f, g.player.y - 18.0f}, kArena);
        g.edeNextShot = elapsed + 400u;
        break;
    case Perk::BooneOverwatch:
        g.booneNextShot = elapsed + 700u;
        break;
    case Perk::TeslaCoil:
        g.teslaNextAt = elapsed + 600u;
        break;
    case Perk::JetDash:
    case Perk::RammingDash:
        g.dashReadyAt = elapsed;
        break;
    case Perk::MineLayer:
        g.nextMineAt = elapsed + 600u;
        break;
    case Perk::NuclearWinter:
        g.nextNuclearTickAt = elapsed + 500u;
        break;
    case Perk::BoomerArtillery:
        g.nextArtilleryAt = elapsed + 1200u;
        break;
    case Perk::Mk2Os:
        if (g.victor.alive) {
            g.victor.shield = 1;
            g.victor.shieldRechargeAt = elapsed + kVictorMk2ShieldRechargeMs;
            AddBlast(g, g.victor.x, g.victor.y, 44.0f, elapsed, 220u, 0x65DFFFu);
        }
        break;
    case Perk::FickleLuck: {
        auto weights = kLuckWeaponWeights[LuckTier(g.luck)];
        const auto curIdx = static_cast<std::size_t>(g.weapon) % kWeaponCount;
        weights[curIdx] = 0;
        int totalWeight = 0;
        for (int w : weights) totalWeight += w;
        Weapon nextW = g.weapon;
        if (totalWeight > 0) {
            int r = static_cast<int>(random(static_cast<std::size_t>(totalWeight)));
            for (std::size_t wi = 0; wi < kWeaponCount; ++wi) {
                if (weights[wi] <= 0) continue;
                if (r < weights[wi]) { nextW = static_cast<Weapon>(wi); break; }
                r -= weights[wi];
            }
        } else {
            const std::size_t pick = (curIdx + 1u + random(kWeaponCount - 1u)) % kWeaponCount;
            nextW = static_cast<Weapon>(pick);
        }
        g.weapon = nextW;
        events.weaponChanged = true;
        break;
    }
    case Perk::Victor: {
        const Point pos = arcade::Clamp({g.player.x + 56.0f, g.player.y}, kArena);
        const bool mk2 = HasPerk(g, Perk::Mk2Os);
        g.victor = {true, pos.x, pos.y, g.facing, kVictorMaxHp, kVictorMaxHp,
                    mk2 ? 1 : 0, elapsed + kVictorMk2ShieldRechargeMs,
                    elapsed + kVictorSafeMs, elapsed + 350u, 0, 0, 0};
        AddBlast(g, pos.x, pos.y, 44.0f, elapsed, 240u, 0xFF9F43u);
        break;
    }
    case Perk::Boomers: {
        const bool dropMine = HasPerk(g, Perk::DemolitionExpert);
        g.airstrikes = {};
        for (std::size_t si = 0; si < kBoomerStrikeCount; ++si) {
            float sx = kWidth * 0.5f;
            float sy = (kHudY + kHeight) * 0.5f;
            bool placed = false;
            for (int attempt = 0; attempt < 48; ++attempt) {
                const float cx = arcade::Uniform(random, 110.0f, kWidth - 110.0f);
                const float cy = arcade::Uniform(random, kHudY + 90.0f, kHeight - 90.0f);
                const float minSep = attempt < 30 ? 150.0f : 95.0f;
                bool ok = true;
                for (std::size_t prev = 0; prev < si; ++prev) {
                    if (std::hypot(cx - g.airstrikes[prev].x, cy - g.airstrikes[prev].y) < minSep) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    sx = cx;
                    sy = cy;
                    placed = true;
                    break;
                }
            }
            if (!placed) {
                const float fx = 0.18f + 0.16f * static_cast<float>(si);
                sx = kWidth * fx;
                sy = kHudY + (kHeight - kHudY) * ((si % 2 == 0) ? 0.35f : 0.65f);
            }
            const unsigned delay = 240u + static_cast<unsigned>(si) * 180u;
            g.airstrikes[si] = {true, sx, sy, kBoomerRadius, kBoomerDamage, dropMine, elapsed, elapsed + delay};
        }
        break;
    }
    default:
        break;
    }

    if (chosen == Perk::FickleLuck) {
        SetBanner(g, SpecOf(g.weapon).name, SpecOf(chosen).accentRgb, elapsed, 1800u);
    } else {
        SetBanner(g, SpecOf(chosen).name, SpecOf(chosen).accentRgb, elapsed, 1700u);
    }
    arcade::Burst(g.sparks, g.now, g.player.x, g.player.y, 12, 0.0f, kPi, 190.0f, true, random);

    // If a massive multi-kill crossed multiple XP thresholds at once, open the next pick right away.
    if (!g.winner && g.perkLevel < kMaxPerkLevel &&
        g.xp >= kXpThresholds[static_cast<std::size_t>(g.perkLevel)]) {
        OpenPerkPicker(g, events, random);
    }
    return true;
}

template <class Random>
void SprayBlood(Game& g, const Ghoul& gh, int dmg, float dirX, float dirY, bool killed, unsigned elapsed, Random& random)
{
    const float len = std::hypot(dirX, dirY);
    const float ux = len > 0.01f ? dirX / len : std::cos(gh.angle + kPi);
    const float uy = len > 0.01f ? dirY / len : std::sin(gh.angle + kPi);
    const float baseAngle = std::atan2(uy, ux);

    const int clampedDmg = std::clamp(dmg, 1, 8);
    const int count = std::clamp(2 + clampedDmg + (killed ? 3 : 0), 3, 10);
    const float baseSpeed = 110.0f + static_cast<float>(clampedDmg) * 42.0f + (killed ? 35.0f : 0.0f);
    const float spread = killed ? 0.85f : (0.38f + static_cast<float>(clampedDmg) * 0.03f);
    const float spawnX = gh.x + ux * (gh.radius * 0.45f);
    const float spawnY = gh.y + uy * (gh.radius * 0.45f);
    const bool radBlood = gh.kind == GhoulKind::Glowing || gh.kind == GhoulKind::Volatile || gh.kind == GhoulKind::Spitter;

    for (int i = 0; i < count; ++i) {
        auto& d = g.blood[g.nextBlood];
        g.nextBlood = (g.nextBlood + 1) % kMaxBlood;
        const float angle = baseAngle + arcade::Uniform(random, -spread, spread);
        const float spd = baseSpeed * arcade::Uniform(random, 0.45f, 1.18f);
        const float sz = 2.4f + (std::min)(2.8f, static_cast<float>(clampedDmg) * 0.34f) * arcade::Uniform(random, 0.75f, 1.25f);
        const unsigned rgb = radBlood
            ? (random(2) == 0 ? 0x4EFFB6u : 0xA6FF5Eu)
            : (random(3) == 0 ? 0xFF4747u : 0xC91F26u);
        d = {true,
             spawnX + arcade::Uniform(random, -3.0f, 3.0f),
             spawnY + arcade::Uniform(random, -3.0f, 3.0f),
             std::cos(angle) * spd,
             std::sin(angle) * spd,
             sz,
             elapsed,
             static_cast<unsigned>(arcade::Uniform(random, 260.0f, 460.0f)) + static_cast<unsigned>(clampedDmg * 18),
             rgb};
    }
}

inline void StepBlood(Game& g, unsigned elapsed, float dt)
{
    const float drag = 1.0f - (std::min)(dt * 4.2f, 1.0f);
    for (auto& d : g.blood) {
        if (!d.on) continue;
        if (elapsed - d.born >= d.life) {
            d.on = false;
            continue;
        }
        d.x = std::clamp(d.x + d.vx * dt, 6.0f, kWidth - 6.0f);
        d.y = std::clamp(d.y + d.vy * dt, kHudY + 6.0f, kHeight - 6.0f);
        d.vx *= drag;
        d.vy *= drag;
    }
}

template <class Random>
void Explode(Game& g, float x, float y, float radius, int damage, float knock, unsigned elapsed, unsigned rgb,
             Events& events, Random& random, bool hurtsPlayer = false, bool applyTeslaDot = false,
             int bloodyChainLeft = -1);

template <class Random>
void HurtPlayer(Game& g, int damage, unsigned elapsed, Events& events, Random& random, bool knockGhouls = true)
{
    if (elapsed < g.safeUntil || g.winner) return;
    g.safeUntil = elapsed + kSafeMs + (HasPerk(g, Perk::Toughness) ? 250u : 0u);
    if (HasPerk(g, Perk::ForceField)) {
        const unsigned rech = HasPerk(g, Perk::EmpCapacitor) ? kEmpForceFieldRechargeMs : kForceFieldRechargeMs;
        g.shieldRechargeAt = elapsed + rech;
    }
    g.shakeUntil = elapsed + 260;
    g.shakeMag = (std::max)(g.shakeMag, damage >= 2 ? 7.0f : 5.0f);
    arcade::Burst(g.sparks, g.now, g.player.x, g.player.y, 10, 0.0f, kPi, 180.0f, true, random);

    if (knockGhouls) {
        // Modest pushback scaled down on higher difficulties so getting boxed in stays dangerous.
        const float pushBase = 36.0f - static_cast<float>(g.level) * 4.5f;
        for (auto& gh : g.ghouls) {
            if (!gh.alive) continue;
            const float dx = gh.x - g.player.x;
            const float dy = gh.y - g.player.y;
            const float d = std::hypot(dx, dy);
            if (d > 0.01f && d < 78.0f) {
                const float push = pushBase * (0.4f + 0.6f * gh.knockResist);
                gh.x = std::clamp(gh.x + (dx / d) * push, 12.0f, kWidth - 12.0f);
                gh.y = std::clamp(gh.y + (dy / d) * push, kHudY + 12.0f, kHeight - 12.0f);
            }
        }
    }

    if (g.shield > 0) {
        --g.shield;
        events.shieldBreak = true;
        if (HasPerk(g, Perk::EmpCapacitor)) {
            events.empBlast = true;
            SetBanner(g, "EMP DISCHARGE!", 0x65DFFFu, elapsed, 1200u);
            Explode(g, g.player.x, g.player.y, kEmpBlastRadius, kEmpBlastDamage, 42.0f, elapsed, 0x65DFFFu,
                    events, random, false, false, 1);
        } else {
            AddBlast(g, g.player.x, g.player.y, 46.0f, elapsed, 220, 0x65DFFF);
            SetBanner(g, "SHIELD ABSORBED!", 0x65DFFF, elapsed, 1100u);
        }
        return;
    }

    events.hit = true;
    g.hp -= damage;
    if (g.hp <= 0) {
        g.hp = 0;
        g.winner = 2;
    }
}

template <class Random>
void HurtVictor(Game& g, int damage, unsigned elapsed, Events& events, Random& random)
{
    if (!g.victor.alive || elapsed < g.victor.safeUntil || g.winner) return;
    g.victor.safeUntil = elapsed + kVictorSafeMs;
    g.victor.hitAt = elapsed;
    if (g.victor.shield > 0) {
        --g.victor.shield;
        g.victor.shieldRechargeAt = elapsed + kVictorMk2ShieldRechargeMs;
        AddBlast(g, g.victor.x, g.victor.y, 42.0f, elapsed, 200u, 0x65DFFFu);
        return;
    }
    if (HasPerk(g, Perk::Mk2Os)) {
        g.victor.shieldRechargeAt = elapsed + kVictorMk2ShieldRechargeMs;
    }
    g.victor.hp -= damage;
    arcade::Burst(g.sparks, g.now, g.victor.x, g.victor.y, 7, 0.0f, kPi, 165.0f, true, random);
    if (g.victor.hp <= 0) {
        const bool mk2 = HasPerk(g, Perk::Mk2Os);
        g.victor.hp = 0;
        g.victor.alive = false;
        g.victor.respawnAt = elapsed + (mk2 ? kVictorMk2RespawnMs : kVictorRespawnMs);
        events.victorDown = true;
        AddBlast(g, g.victor.x, g.victor.y, 64.0f, elapsed, 300u, 0xFF9F43u);
        SetBanner(g, mk2 ? "VICTOR DOWN! 8S" : "VICTOR DOWN! 12S", 0xFF9F43u, elapsed, 1500u);
    } else {
        events.victorHit = true;
    }
}

template <class Random>
void MaybeDropPickup(Game& g, GhoulKind killedKind, float x, float y, unsigned elapsed, Random& random)
{
    if (g.winner || killedKind == GhoulKind::Swarmer) return;
    Pickup* slot = nullptr;
    for (auto& p : g.pickups) {
        if (!p.on) { slot = &p; break; }
    }
    if (!slot) return;
    int chancePm = PickupChancePermille(g.luck, IsElite(killedKind));
    if (HasPerk(g, Perk::ChemResistant)) chancePm = (chancePm * 3) / 2;
    if (static_cast<int>(random(1000)) >= chancePm) return;

    PickupKind pk = PickupKind::Turbo;
    if (g.hp < g.maxHp && random(100) < 34) {
        pk = PickupKind::Stimpak;
    } else {
        const int r = static_cast<int>(random(100));
        if (r < 15) pk = PickupKind::Turbo;
        else if (r < 28) pk = PickupKind::Psycho;
        else if (r < 41) pk = PickupKind::Pulse;
        else if (r < 54) pk = PickupKind::Cryo;
        else if (r < 66) pk = PickupKind::Turret;
        else if (r < 77) pk = PickupKind::StealthBoy;
        else if (r < 88) pk = PickupKind::Quantum;
        else pk = (g.weapon != Weapon::FatMan) ? PickupKind::WeaponDrop : PickupKind::Psycho;
    }
    *slot = {true, pk, std::clamp(x, 42.0f, kWidth - 42.0f),
             std::clamp(y, kHudY + 34.0f, kHeight - 38.0f), elapsed};
}

template <class Random>
GhoulKind PickGhoulKind(const Game& g, bool preferElite, Random& random)
{
    const int w = (std::max)(1, g.wavesSpawned);
    if (preferElite) {
        // Vanguard elites for ElitePhalanx waves.
        const int r = static_cast<int>(random(100));
        if (g.level >= 2 && w >= 3 && r < 28) return GhoulKind::Gargantua;
        if (g.level >= 2 && w >= 2 && r < 52) return GhoulKind::Matriarch;
        if (g.level >= 2 && r < 76) return GhoulKind::Reaver;
        if (g.level >= 1) return GhoulKind::Armored;
        return GhoulKind::Glowing;
    }

    const int roll = static_cast<int>(random(100));
    int acc = 0;
    if (w >= 3 && roll < (acc += g.skill.gargantuaPct)) return GhoulKind::Gargantua;
    if (w >= 2 && roll < (acc += g.skill.matriarchPct)) return GhoulKind::Matriarch;
    if (w >= 2 && roll < (acc += g.skill.reaverPct)) return GhoulKind::Reaver;
    if (w >= 2 && roll < (acc += g.skill.armoredPct)) return GhoulKind::Armored;
    if (w >= 2 && roll < (acc += g.skill.spitterPct)) return GhoulKind::Spitter;
    if (w >= 2 && roll < (acc += g.skill.volatilePct)) return GhoulKind::Volatile;
    if (w >= 1 && roll < (acc += g.skill.glowingPct)) return GhoulKind::Glowing;
    if (w >= 1 && roll < (acc += g.skill.leaperPct)) return GhoulKind::Leaper;
    if (roll < (acc += g.skill.flankerPct)) return GhoulKind::Flanker;
    if (roll < (acc += g.skill.runnerPct)) return GhoulKind::Runner;
    return GhoulKind::Feral;
}

template <class Random>
bool SpawnGhoulAt(Game& g, GhoulKind kind, float x, float y, unsigned elapsed, Random& random, bool respectCap = true)
{
    std::size_t active = 0;
    Ghoul* slot = nullptr;
    for (auto& gh : g.ghouls) {
        if (gh.alive) ++active;
        else if (!slot) slot = &gh;
    }
    if (!slot || (respectCap && active >= g.skill.maxActive)) return false;

    Ghoul gh{};
    gh.alive = true;
    gh.kind = kind;
    gh.x = std::clamp(x, 12.0f, kWidth - 12.0f);
    gh.y = std::clamp(y, kHudY + 12.0f, kHeight - 12.0f);
    gh.stride = arcade::Uniform(random, 0.0f, 2.0f * kPi);
    gh.wanderAngle = arcade::Uniform(random, 0.0f, 2.0f * kPi);
    gh.flankSign = random(2) == 0 ? 1.0f : -1.0f;

    switch (kind) {
    case GhoulKind::Swarmer:
        gh.hp = gh.maxHp = 1;
        gh.speed = 144.0f * g.skill.speedScale;
        gh.radius = 7.5f;
        gh.knockResist = 1.3f;
        break;
    case GhoulKind::Runner:
        gh.hp = gh.maxHp = 1;
        gh.speed = 132.0f * g.skill.speedScale;
        gh.radius = 10.5f;
        break;
    case GhoulKind::Flanker:
        gh.hp = gh.maxHp = 2;
        gh.speed = 114.0f * g.skill.speedScale;
        gh.radius = 11.5f;
        break;
    case GhoulKind::Leaper:
        gh.hp = gh.maxHp = 2;
        gh.speed = 96.0f * g.skill.speedScale;
        gh.radius = 11.5f;
        gh.actionAt = elapsed + 700u + static_cast<unsigned>(random(700));
        break;
    case GhoulKind::Glowing:
        gh.hp = gh.maxHp = 3 + (g.level >= 3 ? 1 : 0);
        gh.speed = 76.0f * g.skill.speedScale;
        gh.radius = 13.5f;
        break;
    case GhoulKind::Volatile:
        gh.hp = gh.maxHp = 2;
        gh.speed = 86.0f * g.skill.speedScale;
        gh.radius = 13.5f;
        break;
    case GhoulKind::Spitter:
        gh.hp = gh.maxHp = 3;
        gh.speed = 72.0f * g.skill.speedScale;
        gh.radius = 13.0f;
        gh.actionAt = elapsed + 1000u + static_cast<unsigned>(random(800));
        break;
    case GhoulKind::Armored:
        gh.hp = gh.maxHp = 6 + (g.level >= 3 ? 2 : 0);
        gh.speed = 64.0f * g.skill.speedScale;
        gh.radius = 15.5f;
        gh.knockResist = 0.15f;
        break;
    case GhoulKind::Reaver:
        gh.hp = gh.maxHp = 5 + (g.level >= 4 ? 1 : 0);
        gh.speed = 64.0f * g.skill.speedScale;
        gh.radius = 15.0f;
        gh.knockResist = 0.55f;
        gh.actionAt = elapsed + 1200u + static_cast<unsigned>(random(900));
        break;
    case GhoulKind::Matriarch:
        gh.hp = gh.maxHp = 8 + (g.level >= 3 ? 2 : 0);
        gh.speed = 44.0f * g.skill.speedScale;
        gh.radius = 18.5f;
        gh.knockResist = 0.28f;
        gh.actionAt = elapsed + 1800u + static_cast<unsigned>(random(900));
        break;
    case GhoulKind::Gargantua:
        gh.hp = gh.maxHp = 10 + (g.level >= 3 ? 3 : 0);
        gh.speed = 52.0f * g.skill.speedScale;
        gh.radius = 22.0f;
        gh.contactDamage = 2;
        gh.knockResist = 0.18f;
        break;
    case GhoulKind::Feral:
    default:
        gh.hp = gh.maxHp = 1 + (g.level >= 3 && g.spawned % 3 == 0 ? 1 : 0);
        gh.speed = 90.0f * g.skill.speedScale;
        gh.radius = 12.0f;
        break;
    }

    gh.angle = std::atan2(g.player.y - gh.y, g.player.x - gh.x);
    *slot = gh;
    ++g.spawned;
    return true;
}

template <class Random>
Point RandomEdgePoint(Random& random, int forcedEdge = -1)
{
    const int edge = forcedEdge >= 0 ? (forcedEdge % 4) : static_cast<int>(random(4));
    if (edge == 0) return {arcade::Uniform(random, 24.0f, kWidth - 24.0f), kHudY + 14.0f};
    if (edge == 1) return {arcade::Uniform(random, 24.0f, kWidth - 24.0f), kHeight - 14.0f};
    if (edge == 2) return {14.0f, arcade::Uniform(random, kHudY + 24.0f, kHeight - 24.0f)};
    return {kWidth - 14.0f, arcade::Uniform(random, kHudY + 24.0f, kHeight - 24.0f)};
}

inline Point CornerPoint(int corner)
{
    switch (corner & 3) {
    case 0: return {22.0f, kHudY + 22.0f};
    case 1: return {kWidth - 22.0f, kHudY + 22.0f};
    case 2: return {kWidth - 22.0f, kHeight - 22.0f};
    default: return {22.0f, kHeight - 22.0f};
    }
}

template <class Random>
void StartNextWave(Game& g, unsigned elapsed, Events& events, Random& random)
{
    ++g.wavesSpawned;
    events.waveStart = true;
    const int size = g.skill.baseWaveSize + (g.wavesSpawned - 1) * g.skill.waveGrowth;
    g.wavePending += size;
    g.waveTotal = g.wavePending;
    g.waveBurstIdx = 0;
    g.nextBurstAt = elapsed + 420u;
    g.nextWaveAt = elapsed + g.skill.wavePeriodMs;
    g.waveParam = static_cast<int>(random(4));

    // Pick tactical pattern for this wave (final wave on Average+ is always PerimeterRing or FourCorners).
    if (g.wavesSpawned == g.skill.waveCount && g.level >= 2) {
        g.wavePattern = SpawnPattern::PerimeterRing;
    } else {
        const SpawnPattern pool[] = {
            SpawnPattern::FourCorners,
            SpawnPattern::PincerRows,
            SpawnPattern::CornerCarousel,
            SpawnPattern::WallRush,
            SpawnPattern::ElitePhalanx,
            SpawnPattern::PerimeterRing
        };
        const std::size_t count = g.wavesSpawned >= 2 ? 6u : 4u;
        g.wavePattern = pool[(static_cast<std::size_t>(g.wavesSpawned - 1) + random(count)) % count];
    }

    // Telegraph active spawn zones on the arena edges.
    switch (g.wavePattern) {
    case SpawnPattern::FourCorners:
    case SpawnPattern::CornerCarousel:
        for (int c = 0; c < 4; ++c) {
            const auto pt = CornerPoint(c);
            AddTelegraph(g, pt.x, pt.y, elapsed, 0xFFC961u);
        }
        SetBanner(g, g.wavePattern == SpawnPattern::FourCorners ? "Wave // Four Corners" : "Wave // Corner Surge",
                  0xFFC961, elapsed, 1500u);
        break;
    case SpawnPattern::PincerRows: {
        const bool horiz = (g.waveParam & 1) == 0;
        if (horiz) {
            for (float x : {kWidth * 0.25f, kWidth * 0.5f, kWidth * 0.75f}) {
                AddTelegraph(g, x, kHudY + 16.0f, elapsed, 0xFF796Cu);
                AddTelegraph(g, x, kHeight - 16.0f, elapsed, 0xFF796Cu);
            }
        } else {
            for (float y : {kHudY + 140.0f, (kHudY + kHeight) * 0.5f, kHeight - 140.0f}) {
                AddTelegraph(g, 16.0f, y, elapsed, 0xFF796Cu);
                AddTelegraph(g, kWidth - 16.0f, y, elapsed, 0xFF796Cu);
            }
        }
        SetBanner(g, "Wave // Pincer Lines", 0xFF796C, elapsed, 1500u);
        break;
    }
    case SpawnPattern::WallRush: {
        const int edge = g.waveParam & 3;
        for (int k = 1; k <= 3; ++k) {
            const float f = static_cast<float>(k) / 4.0f;
            if (edge == 0) AddTelegraph(g, kWidth * f, kHudY + 16.0f, elapsed, 0xFF9F43u);
            else if (edge == 1) AddTelegraph(g, kWidth * f, kHeight - 16.0f, elapsed, 0xFF9F43u);
            else if (edge == 2) AddTelegraph(g, 16.0f, kHudY + (kHeight - kHudY) * f, elapsed, 0xFF9F43u);
            else AddTelegraph(g, kWidth - 16.0f, kHudY + (kHeight - kHudY) * f, elapsed, 0xFF9F43u);
        }
        SetBanner(g, "Wave // Horde Wall", 0xFF9F43, elapsed, 1500u);
        break;
    }
    case SpawnPattern::PerimeterRing:
        for (int c = 0; c < 4; ++c) {
            const auto pt = CornerPoint(c);
            AddTelegraph(g, pt.x, pt.y, elapsed, 0xFF4D6Du);
        }
        AddTelegraph(g, kWidth * 0.5f, kHudY + 16.0f, elapsed, 0xFF4D6Du);
        AddTelegraph(g, kWidth * 0.5f, kHeight - 16.0f, elapsed, 0xFF4D6Du);
        AddTelegraph(g, 16.0f, (kHudY + kHeight) * 0.5f, elapsed, 0xFF4D6Du);
        AddTelegraph(g, kWidth - 16.0f, (kHudY + kHeight) * 0.5f, elapsed, 0xFF4D6Du);
        SetBanner(g, g.wavesSpawned == g.skill.waveCount ? "Final Wave // Encirclement!" : "Wave // Perimeter Ring",
                  0xFF4D6D, elapsed, 1800u);
        break;
    case SpawnPattern::ElitePhalanx: {
        const auto p1 = CornerPoint(g.waveParam);
        const auto p2 = CornerPoint(g.waveParam + 2);
        AddTelegraph(g, p1.x, p1.y, elapsed, 0xFF4D6Du);
        AddTelegraph(g, p2.x, p2.y, elapsed, 0xFF4D6Du);
        SetBanner(g, "Wave // Elite Vanguard", 0xFF4D6D, elapsed, 1600u);
        break;
    }
    }
}

template <class Random>
void SpawnWaveBurst(Game& g, unsigned elapsed, Random& random)
{
    if (g.wavePending <= 0) return;

    const int burst = (g.wavePattern == SpawnPattern::FourCorners || g.wavePattern == SpawnPattern::PerimeterRing) ? 4
                    : (g.wavePattern == SpawnPattern::PincerRows || g.wavePattern == SpawnPattern::WallRush) ? 4
                    : 3;
    int spawnedNow = 0;
    for (int b = 0; b < burst && g.wavePending > 0; ++b) {
        const int idx = g.waveBurstIdx;
        const int total = (std::max)(1, g.waveTotal);
        Point pt{};
        bool preferElite = false;

        switch (g.wavePattern) {
        case SpawnPattern::FourCorners: {
            const auto c = CornerPoint(idx);
            pt = {c.x + arcade::Uniform(random, -22.0f, 22.0f), c.y + arcade::Uniform(random, -22.0f, 22.0f)};
            break;
        }
        case SpawnPattern::CornerCarousel: {
            const int corner = (g.waveParam + idx / 3) & 3;
            const auto c = CornerPoint(corner);
            pt = {c.x + arcade::Uniform(random, -26.0f, 26.0f), c.y + arcade::Uniform(random, -26.0f, 26.0f)};
            break;
        }
        case SpawnPattern::PincerRows: {
            const bool horiz = (g.waveParam & 1) == 0;
            const int pairIdx = idx / 2;
            const int pairTotal = (std::max)(1, (total + 1) / 2);
            const float u = (static_cast<float>(pairIdx) + 0.5f) / static_cast<float>(pairTotal);
            if (horiz) {
                pt = {36.0f + u * (kWidth - 72.0f), (idx & 1) == 0 ? kHudY + 14.0f : kHeight - 14.0f};
            } else {
                pt = {(idx & 1) == 0 ? 14.0f : kWidth - 14.0f, kHudY + 32.0f + u * (kHeight - kHudY - 64.0f)};
            }
            break;
        }
        case SpawnPattern::WallRush: {
            const int edge = g.waveParam & 3;
            const bool flank = (idx % 5 == 4);
            if (flank) {
                const int opp = (edge ^ 1);
                pt = RandomEdgePoint(random, opp);
            } else {
                const float u = (static_cast<float>(idx) + 0.5f) / static_cast<float>(total);
                if (edge == 0) pt = {30.0f + u * (kWidth - 60.0f), kHudY + 14.0f};
                else if (edge == 1) pt = {30.0f + u * (kWidth - 60.0f), kHeight - 14.0f};
                else if (edge == 2) pt = {14.0f, kHudY + 28.0f + u * (kHeight - kHudY - 56.0f)};
                else pt = {kWidth - 14.0f, kHudY + 28.0f + u * (kHeight - kHudY - 56.0f)};
            }
            break;
        }
        case SpawnPattern::PerimeterRing: {
            const float ang = (2.0f * kPi * static_cast<float>(idx)) / static_cast<float>(total);
            const float cx = kWidth * 0.5f;
            const float cy = (kHudY + kHeight) * 0.5f;
            const float rx = kWidth * 0.5f - 16.0f;
            const float ry = (kHeight - kHudY) * 0.5f - 16.0f;
            const float ux = std::cos(ang), uy = std::sin(ang);
            const float t = (std::min)(std::fabs(ux) > 1e-4f ? rx / std::fabs(ux) : 1e6f,
                                       std::fabs(uy) > 1e-4f ? ry / std::fabs(uy) : 1e6f);
            pt = {cx + ux * t, cy + uy * t};
            break;
        }
        case SpawnPattern::ElitePhalanx: {
            const int corner = (g.waveParam + ((idx & 1) ? 2 : 0)) & 3;
            const auto c = CornerPoint(corner);
            pt = {c.x + arcade::Uniform(random, -30.0f, 30.0f), c.y + arcade::Uniform(random, -30.0f, 30.0f)};
            preferElite = (idx < 3 || idx % 4 == 0);
            break;
        }
        }

        GhoulKind kind = PickGhoulKind(g, preferElite, random);
        if (g.wavePattern == SpawnPattern::WallRush && (idx % 5 == 4)) {
            kind = random(2) == 0 ? GhoulKind::Runner : GhoulKind::Flanker;
        }
        if (!SpawnGhoulAt(g, kind, pt.x, pt.y, elapsed, random, true)) break;
        --g.wavePending;
        ++g.waveBurstIdx;
        ++spawnedNow;
    }

    const unsigned cd = (g.wavePattern == SpawnPattern::CornerCarousel) ? 540u
                      : (g.wavePattern == SpawnPattern::PerimeterRing) ? 260u : 360u;
    g.nextBurstAt = elapsed + (spawnedNow > 0 ? cd : 250u);
}

template <class Random>
void DamageGhoul(Game& g, Ghoul& gh, int dmg, float pushX, float pushY, unsigned elapsed, Events& events, Random& random,
                 int bloodyChainLeft = -1);

template <class Random>
void Explode(Game& g, float x, float y, float radius, int damage, float knock, unsigned elapsed, unsigned rgb,
             Events& events, Random& random, bool hurtsPlayer, bool applyTeslaDot,
             int bloodyChainLeft)
{
    AddBlast(g, x, y, radius, elapsed, radius > 105.0f ? 420u : 260u, rgb);
    events.blast = true;
    const float mag = radius > 105.0f ? 6.5f : 3.4f;
    g.shakeUntil = elapsed + (radius > 105.0f ? 320u : 170u);
    g.shakeMag = (std::max)(g.shakeMag, mag);
    arcade::Burst(g.sparks, g.now, x, y, radius > 105.0f ? 14 : 8, 0.0f, kPi,
                  radius > 105.0f ? 260.0f : 165.0f, true, random);
    if (hurtsPlayer && std::hypot(g.player.x - x, g.player.y - y) <= radius + kPlayerRadius) {
        HurtPlayer(g, 1, elapsed, events, random, false);
        if (g.winner) return;
    }
    if (hurtsPlayer && g.victor.alive && std::hypot(g.victor.x - x, g.victor.y - y) <= radius + kVictorRadius) {
        HurtVictor(g, 1, elapsed, events, random);
    }
    if (damage <= 0) return;
    for (auto& gh : g.ghouls) {
        if (!gh.alive) continue;
        const float dx = gh.x - x;
        const float dy = gh.y - y;
        const float dist = std::hypot(dx, dy);
        if (dist > radius + gh.radius) continue;
        const float inv = dist > 0.1f ? 1.0f / dist : 1.0f;
        DamageGhoul(g, gh, damage, dx * inv * knock, dy * inv * knock, elapsed, events, random, bloodyChainLeft);
        if (applyTeslaDot && gh.alive && !(gh.kind == GhoulKind::Volatile && gh.state == 1)) {
            gh.teslaTicks = 2;
            gh.teslaNextAt = elapsed + 650u;
        }
        if (g.winner) return;
    }
}

template <class Random>
void TriggerSuperSlam(Game& g, float x, float y, unsigned elapsed, Events& events, Random& random)
{
    AddBlast(g, x, y, 65.0f, elapsed, 220u, 0xFFC961u);
    for (auto& gh : g.ghouls) {
        if (!gh.alive) continue;
        const float dx = gh.x - x;
        const float dy = gh.y - y;
        const float d = std::hypot(dx, dy);
        if (d > 65.0f + gh.radius) continue;
        if (gh.state == 1 && gh.kind != GhoulKind::Volatile) {
            gh.state = 0;
            gh.actionAt = elapsed + 900u;
        }
        const float inv = d > 0.1f ? 1.0f / d : 1.0f;
        DamageGhoul(g, gh, 2, dx * inv * 32.0f, dy * inv * 32.0f, elapsed, events, random, 0);
        if (g.winner) return;
    }
}

template <class Random>
void DamageGhoul(Game& g, Ghoul& gh, int dmg, float pushX, float pushY, unsigned elapsed, Events& events, Random& random,
                 int bloodyChainLeft)
{
    if (!gh.alive) return;
    const float kr = HasPerk(g, Perk::StoppingPower)
        ? (gh.knockResist + (1.0f - gh.knockResist) * 0.5f)
        : gh.knockResist;
    // Volatile ghoul already primed to explode: bullets knock it back but never cancel the blast.
    if (gh.kind == GhoulKind::Volatile && gh.state == 1) {
        gh.hitAt = elapsed;
        events.hitGhoul = true;
        gh.x = std::clamp(gh.x + pushX * kr, 10.0f, kWidth - 10.0f);
        gh.y = std::clamp(gh.y + pushY * kr, kHudY + 10.0f, kHeight - 10.0f);
        arcade::Burst(g.sparks, g.now, gh.x, gh.y, 2, std::atan2(pushY, pushX), 1.0f, 95.0f, false, random);
        return;
    }
    gh.hp -= dmg;
    gh.hitAt = elapsed;
    events.hitGhoul = true;
    gh.x = std::clamp(gh.x + pushX * kr, 10.0f, kWidth - 10.0f);
    gh.y = std::clamp(gh.y + pushY * kr, kHudY + 10.0f, kHeight - 10.0f);

    // Volatile ghoul primes to explode instead of vanishing immediately when killed by shots.
    if (gh.kind == GhoulKind::Volatile && gh.hp <= 0 && gh.state == 0) {
        gh.hp = 1;
        gh.state = 1;
        gh.stateAt = elapsed;
        gh.stateEnd = elapsed + 440u;
        events.telegraph = true;
        SprayBlood(g, gh, dmg, pushX, pushY, false, elapsed, random);
        return;
    }

    const bool killed = gh.hp <= 0;
    SprayBlood(g, gh, dmg, pushX, pushY, killed, elapsed, random);

    if (!killed) {
        arcade::Burst(g.sparks, g.now, gh.x, gh.y, 2, std::atan2(pushY, pushX), 1.0f, 95.0f, false, random);
        return;
    }
    const GhoulKind killedKind = gh.kind;
    const float kx = gh.x, ky = gh.y;
    gh.alive = false;
    events.kill = true;
    ++g.kills;
    arcade::Burst(g.sparks, g.now, kx, ky, IsElite(killedKind) ? 10 : 5, 0.0f, kPi, 155.0f, true, random);
    if (killedKind == GhoulKind::Glowing) {
        AddBlast(g, kx, ky, 52.0f, elapsed, 240, 0x4EFFB6);
    } else if (killedKind == GhoulKind::Spitter) {
        AddPuddle(g, kx, ky, elapsed);
    }
    const int chain = bloodyChainLeft < 0 ? (HasPerk(g, Perk::ShrapnelChain) ? 2 : 1) : bloodyChainLeft;
    if (chain > 0 && HasPerk(g, Perk::BloodyMess)) {
        const bool shrap = HasPerk(g, Perk::ShrapnelChain);
        Explode(g, kx, ky, shrap ? 72.0f : 50.0f, shrap ? 3 : 2, 18.0f, elapsed, 0xFF4747u,
                events, random, false, false, chain - 1);
        if (g.winner) return;
    }
    CheckVictory(g);
    if (!g.winner) {
        AwardXp(g, killedKind, elapsed, events, random);
        MaybeDropPickup(g, killedKind, kx, ky, elapsed, random);
    }
}

template <class Random>
void FireWeapon(Game& g, unsigned elapsed, Events& events, Random& random)
{
    const auto& spec = SpecOf(g.weapon);
    const bool psycho = elapsed < g.psychoUntil;
    const bool hasFinesse = HasPerk(g, Perk::Finesse);
    const int critPct = hasFinesse ? (HasPerk(g, Perk::Spotter) ? 25 : 15) : 0;
    const bool hasPiercing = HasPerk(g, Perk::PiercingStrike);
    const bool hasStopping = HasPerk(g, Perk::StoppingPower);
    const bool hasStorm = HasPerk(g, Perk::BulletStorm);
    const int autoBonus = (HasPerk(g, Perk::Commando) && IsAutomatic(g.weapon)) ? 1 : 0;
    const int baseDmg = (spec.damage + autoBonus) * (psycho ? 2 : 1);
    const float knock = spec.knockback * (hasStopping ? 1.50f : 1.0f);
    const float splash = (spec.splash > 0.0f && hasPiercing) ? (spec.splash * 1.25f) : spec.splash;
    const int pierce = (spec.splash <= 0.0f && hasPiercing && spec.pierce >= 0) ? (spec.pierce + 1) : spec.pierce;
    const float spread = hasStorm ? (spec.spread * 0.75f) : spec.spread;
    ++g.shotCounter;
    const int extraPellets = (hasStorm && !spec.beam && (g.shotCounter % 4 == 0)) ? 1 : 0;
    const float baseAngle = g.facing;
    const float muzzleX = g.player.x + std::cos(baseAngle) * 14.0f;
    const float muzzleY = g.player.y + std::sin(baseAngle) * 14.0f;
    g.flashAt = elapsed;
    events.shot = true;

    if (g.weapon == Weapon::AntiMateriel || g.weapon == Weapon::MissileLauncher || g.weapon == Weapon::TeslaBeaton) {
        g.shakeUntil = (std::max)(g.shakeUntil, elapsed + 130u);
        g.shakeMag = (std::max)(g.shakeMag, g.weapon == Weapon::AntiMateriel ? 3.2f : 2.6f);
    }

    if (spec.beam) {
        const bool crit = critPct > 0 && static_cast<int>(random(100)) < critPct;
        const int dmg = crit ? baseDmg * 2 : baseDmg;
        const float angle = baseAngle + arcade::Uniform(random, -spread, spread);
        const float ux = std::cos(angle), uy = std::sin(angle);
        const bool isTesla = g.weapon == Weapon::TeslaBeaton;
        if (isTesla) {
            float bestAlong = spec.range;
            float from = 0.0f, wallTo = spec.range;
            if (arcade::ClipLine(muzzleX, muzzleY, angle, 12.0f, kHudY + 12.0f, kWidth - 12.0f, kHeight - 12.0f, from, wallTo)) {
                bestAlong = (std::min)(bestAlong, (std::max)(16.0f, wallTo));
            }
            for (const auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                const float relX = gh.x - muzzleX;
                const float relY = gh.y - muzzleY;
                const float along = relX * ux + relY * uy;
                if (along < 0.0f || along > bestAlong) continue;
                const float perp = std::fabs(relX * (-uy) + relY * ux);
                if (perp <= gh.radius + spec.hitWidth) {
                    bestAlong = along;
                }
            }
            const float endX = std::clamp(muzzleX + ux * bestAlong, 12.0f, kWidth - 12.0f);
            const float endY = std::clamp(muzzleY + uy * bestAlong, kHudY + 12.0f, kHeight - 12.0f);
            AddBeam(g, muzzleX, muzzleY, endX, endY, elapsed, psycho || crit, true, false, false);
            events.teslaBlast = true;
            Explode(g, endX, endY, splash, dmg, knock, elapsed, crit ? 0xFFC961u : 0x65DFFFu, events, random, false, true, -1);
            if (crit && HasPerk(g, Perk::SuperSlam) && !g.winner) {
                TriggerSuperSlam(g, endX, endY, elapsed, events, random);
            }
            return;
        }
        float clipLen = spec.range;
        float from = 0.0f, wallTo = spec.range;
        if (arcade::ClipLine(muzzleX, muzzleY, angle, 12.0f, kHudY + 12.0f, kWidth - 12.0f, kHeight - 12.0f, from, wallTo)) {
            clipLen = (std::min)(clipLen, (std::max)(16.0f, wallTo));
        }
        const float endX = muzzleX + ux * clipLen;
        const float endY = muzzleY + uy * clipLen;
        AddBeam(g, muzzleX, muzzleY, endX, endY, elapsed, psycho || crit, false, false, false);
        const int maxHits = pierce < 0 ? 99 : (pierce + 1);
        int hits = 0;
        for (auto& gh : g.ghouls) {
            if (!gh.alive || hits >= maxHits) continue;
            const float relX = gh.x - muzzleX;
            const float relY = gh.y - muzzleY;
            const float along = relX * ux + relY * uy;
            if (along < 0.0f || along > clipLen) continue;
            const float perp = std::fabs(relX * (-uy) + relY * ux);
            if (perp <= gh.radius + spec.hitWidth) {
                ++hits;
                const float hx = gh.x, hy = gh.y;
                DamageGhoul(g, gh, dmg, ux * knock, uy * knock, elapsed, events, random);
                if (crit && HasPerk(g, Perk::SuperSlam) && !g.winner) {
                    TriggerSuperSlam(g, hx, hy, elapsed, events, random);
                }
                if (g.winner) return;
            }
        }
        return;
    }

    const int totalPellets = spec.pellets + extraPellets;
    for (int i = 0; i < totalPellets; ++i) {
        const bool crit = critPct > 0 && static_cast<int>(random(100)) < critPct;
        const int dmg = crit ? baseDmg * 2 : baseDmg;
        const float offset = totalPellets > 1
            ? spread * (static_cast<float>(i) / static_cast<float>(totalPellets - 1) - 0.5f) +
              arcade::Uniform(random, -0.04f, 0.04f)
            : arcade::Uniform(random, -spread, spread);
        const float angle = baseAngle + offset;
        for (auto& b : g.bullets) {
            if (b.on) continue;
            b = {true, muzzleX, muzzleY, std::cos(angle) * spec.speed, std::sin(angle) * spec.speed,
                 0.0f, spec.range, splash, knock, spec.hitWidth, dmg, pierce, 0ull,
                 spec.flame, g.weapon == Weapon::Plasma, g.weapon == Weapon::FatMan,
                 g.weapon == Weapon::Sniper, g.weapon == Weapon::AntiMateriel,
                 g.weapon == Weapon::GrenadeRifle, g.weapon == Weapon::MissileLauncher,
                 g.weapon == Weapon::GatlingLaser, psycho, false, crit};
            break;
        }
    }
}

template <class Random>
void UpgradeWeapon(Game& g, unsigned elapsed, Events& events, Random& random)
{
    const auto cur = static_cast<std::size_t>(g.weapon);
    if (cur + 1 >= kWeaponCount) {
        g.psychoUntil = (std::max)(g.psychoUntil, elapsed + kPsychoMs);
        SetBanner(g, "PSYCHO OVERDRIVE!", 0xFF796C, elapsed);
        return;
    }
    const std::size_t span = kWeaponCount - (cur + 1);
    const std::size_t next = cur + 1 + (span > 1 ? random((std::min)(span, static_cast<std::size_t>(3))) : 0);
    g.weapon = static_cast<Weapon>((std::min)(next, kWeaponCount - 1));
    events.weaponChanged = true;
    SetBanner(g, SpecOf(g.weapon).name, 0xFFC961, elapsed, 1800u);
}

template <class Random>
void Tick(Game& g, unsigned elapsed, unsigned sliceMs, float dt, Point move, Point aim, Events& events, Random& random,
          bool dashPressed = false)
{
    g.aim = arcade::Clamp(aim, {8.0f, kHudY + 8.0f, kWidth - 8.0f, kHeight - 8.0f});
    if (std::hypot(g.aim.x - g.player.x, g.aim.y - g.player.y) > 2.0f) {
        g.facing = std::atan2(g.aim.y - g.player.y, g.aim.x - g.player.x);
    }

    StepBlood(g, elapsed, dt);

    // Slot machine intro: spin and lock weapon before combat starts.
    if (elapsed < kSlotMs) {
        if (!g.locked && elapsed >= kSlotSpinMs) {
            g.locked = true;
            events.lock = true;
            arcade::Burst(g.sparks, g.now, kWidth / 2.0f, (kHudY + kHeight) * 0.5f, 14, 0.0f, kPi, 200.0f, true, random);
        }
        return;
    }
    if (!g.locked) {
        g.locked = true;
        events.lock = true;
    }

    // Expire spawn telegraphs and rad puddles.
    for (auto& tg : g.telegraphs) {
        if (tg.on && elapsed - tg.born >= tg.duration) tg.on = false;
    }
    for (auto& pd : g.puddles) {
        if (pd.on && elapsed >= pd.until) pd.on = false;
    }

    // Monocyte Breeder (Toughness II): passively restore +1 HP every 20s.
    if (HasPerk(g, Perk::MonocyteBreeder) && elapsed >= g.nextRegenAt) {
        g.nextRegenAt = elapsed + kRegenIntervalMs;
        if (g.hp < g.maxHp) {
            ++g.hp;
            events.regenHeal = true;
            AddBlast(g, g.player.x, g.player.y, 38.0f, elapsed, 220u, 0x4EFFB6u);
            SetBanner(g, "MONOCYTE +1 HP", 0x4EFFB6u, elapsed, 1200u);
        }
    }

    // Force Field perk: auto-recharge energy shield after 15s (or 11s with EMP Capacitor) without damage.
    if (HasPerk(g, Perk::ForceField) && g.shield == 0 && elapsed >= g.shieldRechargeAt) {
        const unsigned rech = HasPerk(g, Perk::EmpCapacitor) ? kEmpForceFieldRechargeMs : kForceFieldRechargeMs;
        g.shield = 1;
        g.shieldRechargeAt = elapsed + rech;
        AddBlast(g, g.player.x, g.player.y, 44.0f, elapsed, 220u, 0x65DFFFu);
        SetBanner(g, "FORCE FIELD UP!", 0x65DFFFu, elapsed, 1100u);
    }

    // Check Glowing One radiation slow aura and Spitter toxic puddles.
    g.radSlowed = false;
    g.inPuddle = false;
    for (const auto& gh : g.ghouls) {
        if (gh.alive && gh.kind == GhoulKind::Glowing &&
            std::hypot(gh.x - g.player.x, gh.y - g.player.y) <= kGlowingAuraRadius) {
            g.radSlowed = true;
            events.geiger = true;
            break;
        }
    }
    for (const auto& pd : g.puddles) {
        if (pd.on && std::hypot(pd.x - g.player.x, pd.y - g.player.y) <= pd.radius + kPlayerRadius * 0.5f) {
            g.inPuddle = true;
            events.geiger = true;
            break;
        }
    }
    if (g.inPuddle && !HasPerk(g, Perk::RadChild)) {
        g.puddleStayMs += sliceMs;
        if (g.puddleStayMs >= kPuddleBurnMs) {
            g.puddleStayMs = 0;
            HurtPlayer(g, 1, elapsed, events, random, false);
            if (g.winner) return;
        }
    } else {
        g.puddleStayMs = 0;
    }

    // Jet Dash (+ Crowd Breaker Tier II + Mine Dash synergy): active burst with i-frames.
    const float len = std::hypot(move.x, move.y);
    const bool ramDash = HasPerk(g, Perk::RammingDash);
    if (dashPressed && HasPerk(g, Perk::JetDash) && elapsed >= g.dashReadyAt) {
        if (len > 0.01f) {
            g.dashDirX = move.x / len;
            g.dashDirY = move.y / len;
        } else {
            g.dashDirX = std::cos(g.facing);
            g.dashDirY = std::sin(g.facing);
        }
        if (HasPerk(g, Perk::MineDash)) {
            AddMine(g, g.player.x, g.player.y, elapsed);
        }
        const unsigned dur = ramDash ? kDashRamDurationMs : kDashDurationMs;
        const unsigned extraIframes = ramDash ? 120u : 80u;
        g.dashUntil = elapsed + dur;
        g.dashReadyAt = elapsed + kDashCooldownMs;
        g.dashHitMask = 0ull;
        g.safeUntil = (std::max)(g.safeUntil, elapsed + dur + extraIframes);
        events.dash = true;
        arcade::Burst(g.sparks, g.now, g.player.x, g.player.y, ramDash ? 14 : 10,
                      std::atan2(-g.dashDirY, -g.dashDirX), 0.7f, 220.0f, true, random);
    }

    // WASD movement (normalized) or active Jet Dash.
    const bool turbo = elapsed < g.turboUntil;
    const bool quantumSpeed = elapsed < g.quantumSpeedUntil;
    const bool surge = elapsed < g.surgeUntil;
    if (elapsed < g.dashUntil) {
        g.player.x += g.dashDirX * kDashSpeed * dt;
        g.player.y += g.dashDirY * kDashSpeed * dt;
        g.player = arcade::Clamp(g.player, kArena);
        g.walkPhase += dt * 18.0f;
        if (ramDash) {
            for (std::size_t gi = 0; gi < kMaxGhouls; ++gi) {
                auto& gh = g.ghouls[gi];
                if (!gh.alive) continue;
                const std::uint64_t bit = 1ull << gi;
                if (g.dashHitMask & bit) continue;
                if (std::hypot(gh.x - g.player.x, gh.y - g.player.y) <= gh.radius + kPlayerRadius + 10.0f) {
                    g.dashHitMask |= bit;
                    events.dashHit = true;
                    DamageGhoul(g, gh, kDashRamDamage, g.dashDirX * 38.0f, g.dashDirY * 38.0f, elapsed, events, random);
                    if (g.winner || g.perkPicker) return;
                }
            }
        }
    } else if (len > 0.01f) {
        float spd = kPlayerSpeed * (std::min)(1.f, len);
        if (g.special.agility >= 8) spd *= 1.15f;
        if (HasPerk(g, Perk::TravelLight)) spd *= 1.15f;
        if (turbo) spd *= 1.24f;
        if (quantumSpeed) spd *= 1.18f;
        if (surge) spd *= HasPerk(g, Perk::Ghoulish) ? 1.25f : 1.15f;
        if (g.radSlowed) {
            float pen = 0.38f;
            if (HasPerk(g, Perk::RadChild)) pen *= 0.50f;
            if (HasPerk(g, Perk::TravelLight)) pen *= 0.75f;
            spd *= (1.0f - pen);
        } else if (g.inPuddle) {
            float pen = 0.28f;
            if (HasPerk(g, Perk::TravelLight)) pen *= 0.75f;
            spd *= (1.0f - pen);
        }
        g.player.x += (move.x / len) * spd * dt;
        g.player.y += (move.y / len) * spd * dt;
        g.player = arcade::Clamp(g.player, kArena);
        g.walkPhase += dt * ((g.radSlowed || g.inPuddle) ? 7.0f : 11.0f);
    }

    // Auto-fire toward aim.
    if (elapsed >= g.nextShot) {
        const auto& spec = SpecOf(g.weapon);
        unsigned cd = turbo ? (std::max)(42u, spec.fireMs / 2) : spec.fireMs;
        if (HasPerk(g, Perk::RapidReload)) cd = (std::max)(36u, (cd * 5u) / 6u);
        if (HasPerk(g, Perk::HairTrigger)) cd = (std::max)(30u, (cd * 5u) / 6u);
        if (surge) cd = (std::max)(30u, (cd * 5u) / 6u);
        g.nextShot = elapsed + cd;
        FireWeapon(g, elapsed, events, random);
        if (g.winner || g.perkPicker) return;
    }

    // ED-E My Love perk: eyebot orbits behind player and zaps nearest ghoul every 1.0s.
    if (HasPerk(g, Perk::EdeMyLove)) {
        const float orbitAng = static_cast<float>(elapsed) * 0.0018f;
        const float targetX = std::clamp(g.player.x + std::cos(orbitAng) * 40.0f, kArena.left, kArena.right);
        const float targetY = std::clamp(g.player.y + std::sin(orbitAng) * 40.0f, kArena.top, kArena.bottom);
        const float follow = (std::min)(1.0f, dt * 6.5f);
        g.ede.x += (targetX - g.ede.x) * follow;
        g.ede.y += (targetY - g.ede.y) * follow;
        if (elapsed >= g.edeNextShot) {
            Ghoul* best = nullptr;
            float bestDist = 340.0f;
            for (auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                const float d = std::hypot(gh.x - g.ede.x, gh.y - g.ede.y);
                if (d < bestDist) { bestDist = d; best = &gh; }
            }
            if (best) {
                g.edeFacing = std::atan2(best->y - g.ede.y, best->x - g.ede.x);
                g.edeNextShot = elapsed + kEdeFireMs;
                g.edeFlashAt = elapsed;
                events.edeShot = true;
                const float ux = std::cos(g.edeFacing), uy = std::sin(g.edeFacing);
                AddBeam(g, g.ede.x + ux * 8.0f, g.ede.y + uy * 8.0f, best->x, best->y, elapsed, false, false, true, false);
                DamageGhoul(g, *best, 2, ux * 12.0f, uy * 12.0f, elapsed, events, random);
                if (g.winner || g.perkPicker) return;
            }
        }
    }

    // Boone's Overwatch perk (+ Spotter synergy: 10 dmg piercing shot).
    if (HasPerk(g, Perk::BooneOverwatch) && elapsed >= g.booneNextShot) {
        Ghoul* best = nullptr;
        int bestHp = -1;
        float bestDist = 1e9f;
        for (auto& gh : g.ghouls) {
            if (!gh.alive || gh.kind == GhoulKind::Swarmer) continue;
            const float d = std::hypot(gh.x - g.player.x, gh.y - g.player.y);
            if (gh.hp > bestHp || (gh.hp == bestHp && d < bestDist)) {
                bestHp = gh.hp;
                bestDist = d;
                best = &gh;
            }
        }
        if (best) {
            const bool spotter = HasPerk(g, Perk::Spotter);
            const int bDmg = spotter ? 10 : 6;
            g.booneNextShot = elapsed + kBooneFireMs;
            events.booneShot = true;
            const float edgeX = best->x < kWidth * 0.5f ? 10.0f : (kWidth - 10.0f);
            const float edgeY = kHudY + 14.0f;
            const float dx = best->x - edgeX, dy = best->y - edgeY;
            const float dl = (std::max)(1.0f, std::hypot(dx, dy));
            const float ux = dx / dl, uy = dy / dl;
            if (spotter) {
                float from = 0.0f, to = 1200.0f;
                const float ang = std::atan2(uy, ux);
                if (arcade::ClipLine(edgeX, edgeY, ang, 8.0f, kHudY + 8.0f, kWidth - 8.0f, kHeight - 8.0f, from, to)) {
                    to = (std::max)(dl, to);
                } else {
                    to = dl;
                }
                AddBeam(g, edgeX, edgeY, edgeX + ux * to, edgeY + uy * to, elapsed, false, false, false, true);
                AddBlast(g, best->x, best->y, 32.0f, elapsed, 200u, 0xFFC961u);
                for (auto& gh : g.ghouls) {
                    if (!gh.alive) continue;
                    const float rx = gh.x - edgeX, ry = gh.y - edgeY;
                    const float along = rx * ux + ry * uy;
                    if (along < 0.0f || along > to) continue;
                    const float perp = std::fabs(rx * (-uy) + ry * ux);
                    if (perp <= gh.radius + 9.0f) {
                        DamageGhoul(g, gh, bDmg, ux * 30.0f, uy * 30.0f, elapsed, events, random);
                        if (g.winner || g.perkPicker) return;
                    }
                }
            } else {
                AddBeam(g, edgeX, edgeY, best->x, best->y, elapsed, false, false, false, true);
                AddBlast(g, best->x, best->y, 26.0f, elapsed, 180u, 0xFFC961u);
                DamageGhoul(g, *best, bDmg, ux * 28.0f, uy * 28.0f, elapsed, events, random);
                if (g.winner || g.perkPicker) return;
            }
        }
    }

    // Tesla Coil perk (+ Arc Link synergy via ED-E): periodic shock arc.
    if (HasPerk(g, Perk::TeslaCoil) && elapsed >= g.teslaNextAt) {
        std::array<Ghoul*, 3> targets{};
        std::array<float, 3> dists{140.0f, 140.0f, 140.0f};
        for (auto& gh : g.ghouls) {
            if (!gh.alive) continue;
            const float d = std::hypot(gh.x - g.player.x, gh.y - g.player.y);
            if (d > 140.0f) continue;
            for (int k = 0; k < 3; ++k) {
                if (d < dists[k]) {
                    for (int s = 2; s > k; --s) { targets[s] = targets[s - 1]; dists[s] = dists[s - 1]; }
                    targets[k] = &gh;
                    dists[k] = d;
                    break;
                }
            }
        }
        bool fired = targets[0] != nullptr;
        if (fired) {
            g.teslaNextAt = elapsed + kTeslaCoilMs;
            events.teslaCoil = true;
            AddBlast(g, g.player.x, g.player.y, 140.0f, elapsed, 220u, 0x65DFFFu);
            for (Ghoul* tgt : targets) {
                if (!tgt || !tgt->alive) continue;
                const float dx = tgt->x - g.player.x, dy = tgt->y - g.player.y;
                const float dl = (std::max)(1.0f, std::hypot(dx, dy));
                AddBeam(g, g.player.x, g.player.y, tgt->x, tgt->y, elapsed, false, true, false, false);
                DamageGhoul(g, *tgt, 2, (dx / dl) * 16.0f, (dy / dl) * 16.0f, elapsed, events, random);
                if (g.winner || g.perkPicker) return;
            }
        }
        if (HasPerk(g, Perk::ArcLink) && HasPerk(g, Perk::EdeMyLove)) {
            std::array<Ghoul*, 2> edeTargets{};
            std::array<float, 2> edeDists{165.0f, 165.0f};
            for (auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                const float d = std::hypot(gh.x - g.ede.x, gh.y - g.ede.y);
                if (d > 165.0f) continue;
                for (int k = 0; k < 2; ++k) {
                    if (d < edeDists[k]) {
                        if (k == 0) { edeTargets[1] = edeTargets[0]; edeDists[1] = edeDists[0]; }
                        edeTargets[k] = &gh;
                        edeDists[k] = d;
                        break;
                    }
                }
            }
            if (edeTargets[0]) {
                if (!fired) {
                    g.teslaNextAt = elapsed + kTeslaCoilMs;
                    events.teslaCoil = true;
                }
                AddBeam(g, g.player.x, g.player.y, g.ede.x, g.ede.y, elapsed, false, true, false, false);
                AddBlast(g, g.ede.x, g.ede.y, 120.0f, elapsed, 200u, 0x65DFFFu);
                for (Ghoul* tgt : edeTargets) {
                    if (!tgt || !tgt->alive) continue;
                    const float dx = tgt->x - g.ede.x, dy = tgt->y - g.ede.y;
                    const float dl = (std::max)(1.0f, std::hypot(dx, dy));
                    AddBeam(g, g.ede.x, g.ede.y, tgt->x, tgt->y, elapsed, false, true, false, false);
                    DamageGhoul(g, *tgt, 3, (dx / dl) * 20.0f, (dy / dl) * 20.0f, elapsed, events, random);
                    if (g.winner || g.perkPicker) return;
                }
            }
        }
    }

    // Mad Bomber perk: periodically drops proximity mines behind player.
    if (HasPerk(g, Perk::MineLayer) && elapsed >= g.nextMineAt) {
        g.nextMineAt = elapsed + kMineIntervalMs;
        AddMine(g, g.player.x, g.player.y, elapsed);
    }

    // Step armed mines: detonate when a ghoul steps on them.
    {
        const bool demo = HasPerk(g, Perk::DemolitionExpert);
        const float mRad = demo ? (kMineRadius * 1.35f) : kMineRadius;
        const int mDmg = demo ? 6 : kMineDamage;
        for (auto& m : g.mines) {
            if (!m.on || elapsed < m.armAt) continue;
            bool tripped = false;
            for (const auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                if (std::hypot(gh.x - m.x, gh.y - m.y) <= gh.radius + 14.0f) {
                    tripped = true;
                    break;
                }
            }
            if (tripped) {
                const float mx = m.x, my = m.y;
                m.on = false;
                events.mineBlast = true;
                Explode(g, mx, my, mRad, mDmg, 34.0f, elapsed, 0xFF9F43u, events, random, false);
                if (g.winner || g.perkPicker) return;
            }
        }
    }

    // Boomer Artillery (Tier II): permanent airstrike every 10s, larger radius & 6 dmg.
    if (HasPerk(g, Perk::BoomerArtillery) && elapsed >= g.nextArtilleryAt) {
        g.nextArtilleryAt = elapsed + kBoomerArtilleryIntervalMs;
        Airstrike* slot = nullptr;
        for (auto& st : g.airstrikes) {
            if (!st.on) { slot = &st; break; }
        }
        if (slot) {
            float tx = arcade::Uniform(random, 120.0f, kWidth - 120.0f);
            float ty = arcade::Uniform(random, kHudY + 95.0f, kHeight - 95.0f);
            // Bias toward a live ghoul cluster if any ghouls are alive.
            std::size_t aliveIdx[kMaxGhouls]{};
            std::size_t aliveN = 0;
            for (std::size_t gi = 0; gi < kMaxGhouls; ++gi) {
                if (g.ghouls[gi].alive) aliveIdx[aliveN++] = gi;
            }
            if (aliveN > 0) {
                const auto& tgt = g.ghouls[aliveIdx[random(aliveN)]];
                tx = std::clamp(tgt.x + arcade::Uniform(random, -24.0f, 24.0f), 90.0f, kWidth - 90.0f);
                ty = std::clamp(tgt.y + arcade::Uniform(random, -24.0f, 24.0f), kHudY + 80.0f, kHeight - 80.0f);
            }
            *slot = {true, tx, ty, kBoomerArtilleryRadius, kBoomerArtilleryDamage,
                     HasPerk(g, Perk::DemolitionExpert), elapsed, elapsed + 620u};
        }
    }

    // Boomers airstrikes detonation.
    for (auto& st : g.airstrikes) {
        if (!st.on) continue;
        if (elapsed >= st.detonateAt) {
            const float sx = st.x, sy = st.y, srad = st.radius;
            const int sdmg = st.damage;
            const bool dropMine = st.dropMine;
            st.on = false;
            events.boomerBlast = true;
            Explode(g, sx, sy, srad, sdmg, 42.0f, elapsed, 0xFF796Cu, events, random, false);
            if (dropMine) AddMine(g, sx, sy, elapsed);
            if (g.winner || g.perkPicker) return;
        }
    }

    // Nuclear Winter synergy: periodic 1 dmg pulse inside expanded slow aura.
    if (HasPerk(g, Perk::NuclearWinter) && elapsed >= g.nextNuclearTickAt) {
        g.nextNuclearTickAt = elapsed + kNuclearWinterTickMs;
        bool hitAny = false;
        for (auto& gh : g.ghouls) {
            if (!gh.alive) continue;
            if (std::hypot(gh.x - g.player.x, gh.y - g.player.y) <= kNuclearWinterRadius + gh.radius) {
                hitAny = true;
                DamageGhoul(g, gh, 1, 0.0f, 0.0f, elapsed, events, random);
                if (g.winner || g.perkPicker) return;
            }
        }
        if (hitAny) {
            AddBlast(g, g.player.x, g.player.y, kNuclearWinterRadius, elapsed, 240u, 0x4EFFB6u);
        }
    }

    // Victor Securitron companion (+ Mk II OS synergy: shield, 5 dmg splash rockets, 8s respawn).
    if (HasPerk(g, Perk::Victor)) {
        const bool mk2 = HasPerk(g, Perk::Mk2Os);
        if (!g.victor.alive) {
            if (elapsed >= g.victor.respawnAt) {
                const Point pos = arcade::Clamp({g.player.x + 56.0f, g.player.y}, kArena);
                g.victor = {true, pos.x, pos.y, g.facing, kVictorMaxHp, kVictorMaxHp,
                            mk2 ? 1 : 0, elapsed + kVictorMk2ShieldRechargeMs,
                            elapsed + 900u, elapsed + 350u, 0, 0, 0};
                AddBlast(g, pos.x, pos.y, 44.0f, elapsed, 260u, 0xFF9F43u);
                arcade::Burst(g.sparks, g.now, pos.x, pos.y, 10, 0.0f, kPi, 180.0f, true, random);
                SetBanner(g, "VICTOR IS BACK!", 0xFF9F43u, elapsed, 1400u);
            }
        } else {
            if (mk2 && g.victor.shield == 0 && elapsed >= g.victor.shieldRechargeAt) {
                g.victor.shield = 1;
                g.victor.shieldRechargeAt = elapsed + kVictorMk2ShieldRechargeMs;
                AddBlast(g, g.victor.x, g.victor.y, 38.0f, elapsed, 200u, 0x65DFFFu);
            }
            Ghoul* nearest = nullptr;
            float nearestDist = 1e9f;
            for (auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                const float d = std::hypot(gh.x - g.victor.x, gh.y - g.victor.y);
                if (d < nearestDist) { nearestDist = d; nearest = &gh; }
            }
            // Hold a forward guard position ~95px from player toward the nearest ghoul (or orbit slowly).
            float guardAng = static_cast<float>(elapsed) * 0.0009f;
            if (nearest) {
                guardAng = std::atan2(nearest->y - g.player.y, nearest->x - g.player.x);
            }
            const Point goal = arcade::Clamp({g.player.x + std::cos(guardAng) * 95.0f,
                                              g.player.y + std::sin(guardAng) * 95.0f}, kArena);
            const float gdx = goal.x - g.victor.x;
            const float gdy = goal.y - g.victor.y;
            const float gd = std::hypot(gdx, gdy);
            if (gd > 6.0f) {
                const float step = (std::min)(gd, kVictorSpeed * dt);
                g.victor.x = std::clamp(g.victor.x + (gdx / gd) * step, kArena.left, kArena.right);
                g.victor.y = std::clamp(g.victor.y + (gdy / gd) * step, kArena.top, kArena.bottom);
            }
            if (nearest) {
                g.victor.facing = std::atan2(nearest->y - g.victor.y, nearest->x - g.victor.x);
            }
            if (nearest && nearestDist <= 380.0f && elapsed >= g.victor.nextShot) {
                g.victor.nextShot = elapsed + kVictorFireMs;
                g.victor.flashAt = elapsed;
                events.victorShot = true;
                const float ux = std::cos(g.victor.facing), uy = std::sin(g.victor.facing);
                const float nx = nearest->x, ny = nearest->y;
                AddBeam(g, g.victor.x + ux * 12.0f, g.victor.y + uy * 12.0f, nx, ny,
                        elapsed, false, false, false, false, true);
                if (mk2) {
                    Explode(g, nx, ny, kVictorMk2Splash, kVictorMk2Damage, 24.0f, elapsed, 0xFF9F43u, events, random, false);
                } else {
                    DamageGhoul(g, *nearest, kVictorDamage, ux * 20.0f, uy * 20.0f, elapsed, events, random);
                }
                if (g.winner || g.perkPicker) return;
            }
        }
    }

    // Deployed Sentry Turret auto-fire.
    if (g.turret.on) {
        if (elapsed >= g.turret.until) {
            g.turret.on = false;
        } else if (elapsed >= g.turret.nextShot) {
            const Ghoul* best = nullptr;
            float bestDist = 360.0f;
            for (const auto& gh : g.ghouls) {
                if (!gh.alive) continue;
                const float d = std::hypot(gh.x - g.turret.x, gh.y - g.turret.y);
                if (d < bestDist) { bestDist = d; best = &gh; }
            }
            if (best) {
                g.turret.facing = std::atan2(best->y - g.turret.y, best->x - g.turret.x);
                g.turret.nextShot = elapsed + 210u;
                g.turret.flashAt = elapsed;
                events.turretShot = true;
                for (auto& b : g.bullets) {
                    if (b.on) continue;
                    const float ux = std::cos(g.turret.facing);
                    const float uy = std::sin(g.turret.facing);
                    b = {true, g.turret.x + ux * 12.0f, g.turret.y + uy * 12.0f,
                         ux * 720.0f, uy * 720.0f, 0.0f, 380.0f, 0.0f, 8.0f, 4.0f, 1, 0, 0ull,
                         false, false, false, false, false, false, false, false, false, true};
                    break;
                }
            }
        }
    }

    // Wave scheduler: timed tactical waves + light background trickle until the final wave finishes.
    if (g.wavesSpawned < g.skill.waveCount && elapsed >= g.nextWaveAt) {
        StartNextWave(g, elapsed, events, random);
    }
    if (g.wavePending > 0 && elapsed >= g.nextBurstAt) {
        SpawnWaveBurst(g, elapsed, random);
    }
    if (g.wavesSpawned > 0 && g.wavesSpawned < g.skill.waveCount && elapsed >= g.nextSpawn) {
        const auto pt = RandomEdgePoint(random);
        SpawnGhoulAt(g, PickGhoulKind(g, false, random), pt.x, pt.y, elapsed, random, true);
        g.nextSpawn = elapsed + g.skill.trickleMs;
    }
    if (g.wavesSpawned >= g.skill.waveCount && g.wavePending == 0 && !g.cleanupAnnounced && ActiveGhoulCount(g) > 0) {
        g.cleanupAnnounced = true;
        SetBanner(g, "Clear remaining ghouls!", 0x4EFFB6, elapsed, 1800u);
    }
    CheckVictory(g);
    if (g.winner) return;

    // Expire visual flashes & blasts.
    for (auto& bf : g.beams) if (bf.on && elapsed - bf.at >= 115) bf.on = false;
    for (auto& bl : g.blasts) if (bl.on && elapsed - bl.at >= bl.duration) bl.on = false;

    // Step Reaver thrown bombs.
    for (auto& bomb : g.bombs) {
        if (!bomb.on) continue;
        if (elapsed >= bomb.detonateAt) {
            bomb.on = false;
            events.reaverBlast = true;
            Explode(g, bomb.tx, bomb.ty, bomb.radius, 0, 0.0f, elapsed, 0xA6FF5E, events, random, true);
            if (g.winner) return;
        }
    }

    // Step Spitter acid projectiles.
    for (auto& sp : g.spits) {
        if (!sp.on) continue;
        sp.x += sp.vx * dt;
        sp.y += sp.vy * dt;
        const bool hitPlayer = elapsed >= g.safeUntil &&
            std::hypot(sp.x - g.player.x, sp.y - g.player.y) <= kPlayerRadius + 7.0f;
        const bool hitVictor = g.victor.alive && elapsed >= g.victor.safeUntil &&
            std::hypot(sp.x - g.victor.x, sp.y - g.victor.y) <= kVictorRadius + 7.0f;
        if (hitPlayer || hitVictor || elapsed >= sp.landAt ||
            sp.x < 12.0f || sp.x > kWidth - 12.0f || sp.y < kHudY + 12.0f || sp.y > kHeight - 12.0f) {
            sp.on = false;
            AddPuddle(g, sp.x, sp.y, elapsed);
            AddBlast(g, sp.x, sp.y, kPuddleRadius, elapsed, 220u, 0xA6FF5Eu);
            if (hitPlayer) {
                HurtPlayer(g, 1, elapsed, events, random, false);
                if (g.winner) return;
            }
            if (hitVictor) {
                HurtVictor(g, 1, elapsed, events, random);
            }
        }
    }

    // Step bullets.
    for (auto& b : g.bullets) {
        if (!b.on) continue;
        const float stepX = b.dx * dt;
        const float stepY = b.dy * dt;
        b.x += stepX;
        b.y += stepY;
        b.traveled += std::hypot(stepX, stepY);
        if (b.x < 4.0f || b.x > kWidth - 4.0f || b.y < kHudY + 2.0f || b.y > kHeight - 4.0f ||
            (b.maxRange > 0.0f && b.traveled >= b.maxRange)) {
            if (b.nuke || b.missile || b.grenade) {
                if (b.nuke) events.nukeBlast = true;
                else if (b.missile) events.missileBlast = true;
                else events.fragBlast = true;
                const unsigned rgb = b.nuke ? 0xFFC961u : (b.missile ? 0xFF9F43u : 0xFFC961u);
                Explode(g, std::clamp(b.x, 18.0f, kWidth - 18.0f), std::clamp(b.y, kHudY + 18.0f, kHeight - 18.0f),
                        b.splash, b.damage, b.knockback, elapsed, rgb, events, random, false);
                if (g.winner || g.perkPicker) return;
            }
            b.on = false;
            continue;
        }
        const float bLen = std::hypot(b.dx, b.dy);
        const float ux = bLen > 0.1f ? b.dx / bLen : 1.0f;
        const float uy = bLen > 0.1f ? b.dy / bLen : 0.0f;
        for (std::size_t gi = 0; gi < kMaxGhouls; ++gi) {
            auto& gh = g.ghouls[gi];
            if (!gh.alive) continue;
            const std::uint64_t bit = 1ull << gi;
            if (b.hitMask & bit) continue;
            const float hitR = gh.radius + b.hitWidth;
            if (std::hypot(b.x - gh.x, b.y - gh.y) > hitR) continue;
            if (b.splash > 0.0f) {
                b.on = false;
                if (b.nuke) events.nukeBlast = true;
                else if (b.missile) events.missileBlast = true;
                else if (b.grenade) events.fragBlast = true;
                else if (b.plasma) events.plasmaBlast = true;
                const unsigned rgb = b.nuke ? 0xFFC961u
                                   : b.missile ? 0xFF9F43u
                                   : b.grenade ? 0xFFC961u : 0x4EFFB6u;
                Explode(g, b.x, b.y, b.splash, b.damage, b.knockback, elapsed,
                        rgb, events, random, false);
                if (b.crit && HasPerk(g, Perk::SuperSlam) && !g.winner) {
                    TriggerSuperSlam(g, b.x, b.y, elapsed, events, random);
                }
                if (g.winner || g.perkPicker) return;
                break;
            }
            b.hitMask |= bit;
            const float hx = gh.x, hy = gh.y;
            DamageGhoul(g, gh, b.damage, ux * b.knockback, uy * b.knockback, elapsed, events, random);
            if (b.crit && HasPerk(g, Perk::SuperSlam) && !g.winner) {
                TriggerSuperSlam(g, hx, hy, elapsed, events, random);
            }
            if (g.winner || g.perkPicker) return;
            if (b.pierceLeft == 0) {
                b.on = false;
                break;
            }
            if (b.pierceLeft > 0) {
                --b.pierceLeft;
            }
        }
    }

    // Pickup check (+ Chem Resistant magnet & +50% buff durations).
    const bool chemRes = HasPerk(g, Perk::ChemResistant);
    const auto buffDur = [&](unsigned baseMs) { return chemRes ? (baseMs * 3u) / 2u : baseMs; };
    for (auto& pk : g.pickups) {
        if (!pk.on) continue;
        if (elapsed - pk.born >= 10000u) {
            pk.on = false;
            continue;
        }
        const float pdx = g.player.x - pk.x;
        const float pdy = g.player.y - pk.y;
        const float pdist = std::hypot(pdx, pdy);
        if (chemRes && pdist > 1.0f && pdist < 110.0f) {
            pk.x += (pdx / pdist) * 190.0f * dt;
            pk.y += (pdy / pdist) * 190.0f * dt;
        }
        if (std::hypot(g.player.x - pk.x, g.player.y - pk.y) <= kPlayerRadius + 16.0f) {
            events.pickup = true;
            events.pickupKind = pk.kind;
            const auto kind = pk.kind;
            const float px = pk.x, py = pk.y;
            pk.on = false;
            if (kind == PickupKind::Stimpak) {
                g.hp = (std::min)(g.maxHp, g.hp + 1);
                SetBanner(g, "STIMPAK +1 HP", 0x4EFFB6, elapsed, 1200u);
            } else if (kind == PickupKind::Turbo) {
                g.turboUntil = elapsed + buffDur(kTurboMs);
                SetBanner(g, "TURBO FIRE!", 0xFFC961, elapsed, 1300u);
            } else if (kind == PickupKind::Pulse) {
                events.pulseBlast = true;
                SetBanner(g, "PULSE BLAST!", 0x65DFFF, elapsed, 1200u);
                Explode(g, px, py, 240.0f, 4, 44.0f, elapsed, 0x65DFFF, events, random, false);
                if (g.winner || g.perkPicker) return;
            } else if (kind == PickupKind::Psycho) {
                g.psychoUntil = elapsed + buffDur(kPsychoMs);
                SetBanner(g, "PSYCHO 2X DMG!", 0xFF796C, elapsed, 1400u);
            } else if (kind == PickupKind::Cryo) {
                g.cryoUntil = elapsed + buffDur(kCryoMs);
                AddBlast(g, px, py, 280.0f, elapsed, 320, 0x65DFFF);
                SetBanner(g, "CRYO FREEZE!", 0x65DFFF, elapsed, 1400u);
            } else if (kind == PickupKind::WeaponDrop) {
                UpgradeWeapon(g, elapsed, events, random);
            } else if (kind == PickupKind::Turret) {
                g.turret = {true, px, py, g.facing, elapsed + buffDur(kTurretMs), elapsed + 160u, 0};
                SetBanner(g, "SENTRY TURRET!", 0xFFC961, elapsed, 1400u);
            } else if (kind == PickupKind::StealthBoy) {
                g.stealthUntil = elapsed + buffDur(kStealthMs);
                SetBanner(g, "STEALTH BOY!", 0x65DFFF, elapsed, 1400u);
            } else if (kind == PickupKind::Quantum) {
                g.shield = 1;
                g.quantumSpeedUntil = elapsed + buffDur(kQuantumSpeedMs);
                SetBanner(g, "QUANTUM SHIELD!", 0x65DFFF, elapsed, 1400u);
            }
        }
    }

    // Move ghouls and run special enemy behaviors.
    const bool cryo = elapsed < g.cryoUntil;
    const bool stealth = elapsed < g.stealthUntil;
    const float cryoScale = cryo ? 0.28f : 1.0f;
    int pendingContactDamage = 0;
    int pendingVictorDamage = 0;

    for (std::size_t i = 0; i < kMaxGhouls; ++i) {
        auto& gh = g.ghouls[i];
        if (!gh.alive) continue;

        // Tesla-Beaton electrical burn DoT ticks.
        if (gh.teslaTicks > 0 && elapsed >= gh.teslaNextAt) {
            --gh.teslaTicks;
            gh.teslaNextAt = elapsed + 650u;
            arcade::Burst(g.sparks, g.now, gh.x, gh.y, 4, 0.0f, kPi, 110.0f, true, random);
            DamageGhoul(g, gh, 1, 0.0f, 0.0f, elapsed, events, random);
            if (g.winner || g.perkPicker) return;
            if (!gh.alive) continue;
        }

        const float distToPlayer = std::hypot(g.player.x - gh.x, g.player.y - gh.y);
        const float distToVictor = g.victor.alive ? std::hypot(g.victor.x - gh.x, g.victor.y - gh.y) : 1e9f;
        const bool chaseVictor = g.victor.alive && (stealth || distToVictor < distToPlayer);
        const bool noTarget = stealth && !chaseVictor;
        const Point targetPos = chaseVictor ? Point{g.victor.x, g.victor.y} : g.player;
        const float dxP = targetPos.x - gh.x;
        const float dyP = targetPos.y - gh.y;
        const float dist = chaseVictor ? distToVictor : distToPlayer;
        const float tx = dist > 0.1f ? dxP / dist : 1.0f;
        const float ty = dist > 0.1f ? dyP / dist : 0.0f;

        // Volatile ghoul detonation countdown.
        if (gh.kind == GhoulKind::Volatile) {
            if (gh.state == 0 && !noTarget && dist <= 58.0f) {
                gh.state = 1;
                gh.stateAt = elapsed;
                gh.stateEnd = elapsed + 680u;
                events.telegraph = true;
            }
            if (gh.state == 1) {
                gh.vx = 0.0f;
                gh.vy = 0.0f;
                if (elapsed >= gh.stateEnd) {
                    gh.alive = false;
                    events.kill = true;
                    events.volatileBlast = true;
                    ++g.kills;
                    const float bx = gh.x, by = gh.y;
                    Explode(g, bx, by, kVolatileBlastRadius, 3, 40.0f, elapsed, 0xFF9F43, events, random, true);
                    if (g.winner || g.perkPicker) return;
                    CheckVictory(g);
                    if (g.winner) return;
                    AwardXp(g, GhoulKind::Volatile, elapsed, events, random);
                    MaybeDropPickup(g, GhoulKind::Volatile, bx, by, elapsed, random);
                    if (g.perkPicker) return;
                }
                continue;
            }
        }

        // Leaper straight-line lunge state machine.
        if (gh.kind == GhoulKind::Leaper) {
            if (gh.state == 0 && !noTarget && !cryo && elapsed >= gh.actionAt && dist >= 80.0f && dist <= 250.0f) {
                gh.state = 1;
                gh.stateAt = elapsed;
                gh.stateEnd = elapsed + 440u;
                gh.aimX = tx;
                gh.aimY = ty;
                gh.angle = std::atan2(ty, tx);
                events.telegraph = true;
            } else if (gh.state == 1) {
                gh.vx = gh.vy = 0.0f;
                if (elapsed >= gh.stateEnd) {
                    gh.state = 2;
                    gh.stateAt = elapsed;
                    gh.stateEnd = elapsed + 350u;
                }
                continue;
            } else if (gh.state == 2) {
                const float leapSpd = 365.0f * g.skill.speedScale * cryoScale;
                gh.vx = gh.aimX * leapSpd;
                gh.vy = gh.aimY * leapSpd;
                gh.x = std::clamp(gh.x + gh.vx * dt, 10.0f, kWidth - 10.0f);
                gh.y = std::clamp(gh.y + gh.vy * dt, kHudY + 10.0f, kHeight - 10.0f);
                gh.angle = std::atan2(gh.aimY, gh.aimX);
                gh.stride += dt * 18.0f;
                if (elapsed >= gh.stateEnd) {
                    gh.state = 3;
                    gh.stateAt = elapsed;
                    gh.stateEnd = elapsed + 420u;
                    gh.actionAt = elapsed + 2100u + static_cast<unsigned>(random(900));
                }
                if (!stealth && elapsed >= g.safeUntil && std::hypot(gh.x - g.player.x, gh.y - g.player.y) <= gh.radius + kPlayerRadius) {
                    pendingContactDamage = (std::max)(pendingContactDamage, gh.contactDamage);
                }
                if (g.victor.alive && elapsed >= g.victor.safeUntil && std::hypot(gh.x - g.victor.x, gh.y - g.victor.y) <= gh.radius + kVictorRadius) {
                    pendingVictorDamage = (std::max)(pendingVictorDamage, gh.contactDamage);
                }
                continue;
            } else if (gh.state == 3 && elapsed >= gh.stateEnd) {
                gh.state = 0;
            }
        }

        // Spitter mid-range acid spit (respects active spit cap so puddles don't flood the arena).
        if (gh.kind == GhoulKind::Spitter) {
            if (gh.state == 0 && !noTarget && !cryo && elapsed >= gh.actionAt &&
                dist >= 110.0f && dist <= 380.0f && ActiveSpitCount(g) < kMaxSpits) {
                gh.state = 1;
                gh.stateAt = elapsed;
                gh.stateEnd = elapsed + 340u;
                gh.angle = std::atan2(ty, tx);
                events.telegraph = true;
            } else if (gh.state == 1) {
                gh.vx = gh.vy = 0.0f;
                if (elapsed >= gh.stateEnd) {
                    gh.state = 0;
                    gh.actionAt = elapsed + 2700u + static_cast<unsigned>(random(900));
                    for (auto& sp : g.spits) {
                        if (sp.on) continue;
                        const float targetX = std::clamp(targetPos.x + arcade::Uniform(random, -22.0f, 22.0f),
                                                         36.0f, kWidth - 36.0f);
                        const float targetY = std::clamp(targetPos.y + arcade::Uniform(random, -22.0f, 22.0f),
                                                         kHudY + 36.0f, kHeight - 36.0f);
                        const float sdx = targetX - gh.x, sdy = targetY - gh.y;
                        const float sdist = (std::max)(1.0f, std::hypot(sdx, sdy));
                        const float spd = 310.0f;
                        const unsigned flightMs = static_cast<unsigned>((sdist / spd) * 1000.0f);
                        sp = {true, gh.x, gh.y, (sdx / sdist) * spd, (sdy / sdist) * spd,
                              targetX, targetY, elapsed, elapsed + (std::max)(180u, flightMs)};
                        break;
                    }
                }
                continue;
            }
        }

        // Reaver radioactive bomb throw (respects active bomb cap so kiting stays possible).
        if (gh.kind == GhoulKind::Reaver) {
            if (gh.state == 0 && !noTarget && !cryo && elapsed >= gh.actionAt &&
                dist >= 100.0f && dist <= 400.0f && ActiveBombCount(g) < kMaxBombs) {
                gh.state = 1;
                gh.stateAt = elapsed;
                gh.stateEnd = elapsed + 300u;
                gh.angle = std::atan2(ty, tx);
                events.telegraph = true;
            } else if (gh.state == 1) {
                gh.vx = gh.vy = 0.0f;
                if (elapsed >= gh.stateEnd) {
                    gh.state = 0;
                    gh.actionAt = elapsed + 2700u + static_cast<unsigned>(random(900));
                    for (auto& bomb : g.bombs) {
                        if (bomb.on) continue;
                        const float targetX = std::clamp(targetPos.x + arcade::Uniform(random, -18.0f, 18.0f),
                                                         44.0f, kWidth - 44.0f);
                        const float targetY = std::clamp(targetPos.y + arcade::Uniform(random, -18.0f, 18.0f),
                                                         kHudY + 44.0f, kHeight - 44.0f);
                        bomb = {true, gh.x, gh.y, targetX, targetY, kReaverBombRadius,
                                elapsed, elapsed + 360u, elapsed + 1340u};
                        break;
                    }
                }
                continue;
            }
        }

        // Matriarch brood-summon state machine.
        if (gh.kind == GhoulKind::Matriarch) {
            if (gh.state == 0 && !noTarget && !cryo && elapsed >= gh.actionAt && dist <= 480.0f) {
                gh.state = 1;
                gh.stateAt = elapsed;
                gh.stateEnd = elapsed + 480u;
                events.telegraph = true;
            } else if (gh.state == 1) {
                gh.vx = gh.vy = 0.0f;
                if (elapsed >= gh.stateEnd) {
                    gh.state = 0;
                    gh.actionAt = elapsed + 3800u + static_cast<unsigned>(random(1000));
                    const int brood = g.level >= 3 ? 3 : 2;
                    for (int k = 0; k < brood; ++k) {
                        const float ang = gh.angle + (static_cast<float>(k) - 0.5f * static_cast<float>(brood - 1)) * 1.1f;
                        SpawnGhoulAt(g, GhoulKind::Swarmer, gh.x + std::cos(ang) * 24.0f,
                                     gh.y + std::sin(ang) * 24.0f, elapsed, random, false);
                    }
                    AddBlast(g, gh.x, gh.y, 40.0f, elapsed, 220u, 0xD966FFu);
                }
                continue;
            }
        }

        // Movement direction: Flanker arcs laterally to cut off kiting; Spitter holds mid-range; others chase.
        float dirX = tx, dirY = ty;
        if (noTarget) {
            gh.wanderAngle += arcade::Uniform(random, -1.6f, 1.6f) * dt;
            dirX = std::cos(gh.wanderAngle);
            dirY = std::sin(gh.wanderAngle);
        } else if (gh.kind == GhoulKind::Flanker && dist > 68.0f) {
            const float arc = std::clamp((dist - 68.0f) / 170.0f, 0.15f, 0.72f) * gh.flankSign;
            dirX = tx - ty * arc;
            dirY = ty + tx * arc;
            const float dl = std::hypot(dirX, dirY);
            if (dl > 0.01f) { dirX /= dl; dirY /= dl; }
        } else if (gh.kind == GhoulKind::Spitter && dist < 175.0f) {
            // Strafe laterally when close enough to spit.
            dirX = -ty * gh.flankSign * 0.75f - tx * 0.25f;
            dirY = tx * gh.flankSign * 0.75f - ty * 0.25f;
        }

        float sepX = 0.0f, sepY = 0.0f;
        for (std::size_t j = 0; j < kMaxGhouls; ++j) {
            if (i == j || !g.ghouls[j].alive) continue;
            const float dx = gh.x - g.ghouls[j].x;
            const float dy = gh.y - g.ghouls[j].y;
            const float d = std::hypot(dx, dy);
            const float minDist = gh.radius + g.ghouls[j].radius + 2.5f;
            if (d > 0.01f && d < minDist) {
                const float push = (minDist - d) / minDist;
                sepX += (dx / d) * push * 0.85f;
                sepY += (dy / d) * push * 0.85f;
            }
        }
        float mx = dirX + sepX;
        float my = dirY + sepY;
        const float mLen = std::hypot(mx, my);
        if (mLen > 0.01f) { mx /= mLen; my /= mLen; }

        const float recoveryScale = (gh.kind == GhoulKind::Leaper && gh.state == 3) ? 0.32f : 1.0f;
        const bool hasCryoAura = HasPerk(g, Perk::CryoAura);
        const float auraR = HasPerk(g, Perk::NuclearWinter) ? kNuclearWinterRadius : kCryoAuraRadius;
        const float auraSlow = (hasCryoAura && distToPlayer <= auraR + gh.radius) ? 0.70f : 1.0f;
        const float moveSpd = gh.speed * cryoScale * auraSlow * recoveryScale * (noTarget ? 0.55f : 1.0f);
        gh.vx = mx * moveSpd;
        gh.vy = my * moveSpd;
        gh.x = std::clamp(gh.x + gh.vx * dt, 10.0f, kWidth - 10.0f);
        gh.y = std::clamp(gh.y + gh.vy * dt, kHudY + 10.0f, kHeight - 10.0f);
        gh.angle = std::atan2(dirY, dirX);
        const float strideRate = (gh.kind == GhoulKind::Runner || gh.kind == GhoulKind::Swarmer) ? 14.0f
                               : (gh.kind == GhoulKind::Gargantua || gh.kind == GhoulKind::Matriarch) ? 5.2f : 8.5f;
        gh.stride += dt * strideRate * cryoScale;

        if (!stealth && elapsed >= g.safeUntil &&
            std::hypot(gh.x - g.player.x, gh.y - g.player.y) <= gh.radius + kPlayerRadius) {
            pendingContactDamage = (std::max)(pendingContactDamage, gh.contactDamage);
        }
        if (g.victor.alive && elapsed >= g.victor.safeUntil &&
            std::hypot(gh.x - g.victor.x, gh.y - g.victor.y) <= gh.radius + kVictorRadius) {
            pendingVictorDamage = (std::max)(pendingVictorDamage, gh.contactDamage);
        }
    }

    if (pendingContactDamage > 0 && elapsed >= g.safeUntil) {
        HurtPlayer(g, pendingContactDamage, elapsed, events, random, true);
    }
    if (pendingVictorDamage > 0 && g.victor.alive && elapsed >= g.victor.safeUntil) {
        HurtVictor(g, pendingVictorDamage, elapsed, events, random);
    }
}

template <class Random>
Events Step(Game& g, unsigned now, Point move, Point aim, Random&& random, bool dashPressed = false)
{
    Events events{};
    if (g.perkPicker && !g.winner) {
        // Freeze combat clock while choosing a perk; keep real clock g.now moving for UI & guard.
        const float travel = static_cast<float>(now - g.now) / 110.f;
        for (int i=0; i<kMaxPerkChoices; ++i)
            g.perkLift[i] = std::clamp(g.perkLift[i] + (i==g.perkSelected ? travel : -travel), 0.f, 1.f);
        g.start += (now - g.now);
        g.now = now;
        g.aim = arcade::Clamp(aim, {8.0f, kHudY + 8.0f, kWidth - 8.0f, kHeight - 8.0f});
        if (g.perkConfirming && now-g.perkConfirmedAt >= kConfirmMs)
            PickPerk(g, g.perkSelected, events, random);
        return events;
    }
    bool pendingDash = dashPressed;
    while (g.now != now && !g.winner && !g.perkPicker) {
        const auto slice = (std::min)(now - g.now, 8u);
        g.now += slice;
        const float dt = static_cast<float>(slice) * 0.001f;
        arcade::StepSparks(g.sparks, g.now, dt, 0.0f);
        Tick(g, g.now - g.start, slice, dt, move, aim, events, random, pendingDash);
        pendingDash = false;
        if (g.winner) {
            events.over = true;
            g.overAt = g.now;
            arcade::Burst(g.sparks, g.now, g.player.x, g.player.y, 20, 0.0f, kPi, 260.0f, true, random);
        }
    }
    if (g.perkPicker && !g.winner && g.now != now) {
        g.start += (now - g.now);
        g.now = now;
    }
    if (g.winner) {
        arcade::StepSparks(g.sparks, now, static_cast<float>(now - g.now) * 0.001f, 0.0f);
        g.now = now;
    }
    return events;
}

}  // namespace horde
