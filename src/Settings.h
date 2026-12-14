#pragma once

#include "Engine.h"
#include "ArcadeRules.h"
#include "SectorState.h"

namespace sth {

// Data\NVSE\Plugins\RobCoArcade.ini, next to the DLL. A missing file or key keeps
// the default.
struct Config {
    bool scienceBrackets = true;
    bool dimRejected = true;
    bool dimJunk = true;
    bool smileys = true;
    bool breathing = true;
    bool grimaces = true;
    bool luckySlots = true;
    bool wildWasteland = true;
    bool arcadeGames = true;
    bool directArcade = false;
    IntroText intro;
    std::string pauseKeyText = "[P] PAUSE", pausePadText = "[BACK] PAUSE";
    std::array<std::string, 5> pauseText{"GAME PAUSED", "RESUME GAME", "RETURN TO HACKING",
                                         "EXIT TERMINAL", "ARCADE TOKEN SPENT"};
    float junk = hints::kJunkScale;
    float rejected = hints::kRejectedScale;
    hints::TokenLook tokenLook = hints::TokenLook::Calm;
    float calmTint = hints::kCalmTint;
    int smileyMaxIntelligence = 3;
    hints::SmileyWeights weights = hints::kSmileyWeights;
    int logWidth = 14;  // Characters after the ">" in one log line.
    float maxBonusXp = 3.0f;      // Bonus multiplier cap on top of the stock reward.
    bool limitStockBrackets = true;
    hints::BracketCaps bracketCaps = hints::kBracketCaps;
    hints::EyesTables eyes;
    hints::LuckyChances luckyChances = hints::kLuckyChances;
    hints::LuckyWeights luckyWeights = hints::kLuckyWeights;
    float jackpotXpBonus = 1.0f;
    bool exploits = true;
    hints::ExploitTiers exploitTiers = hints::kExploitTiers;
    hints::ExploitMinimums exploitMinimums;
    int riskMinLiveWords = 3;
    int peekDurationMs = 1500;
    float overclockXpBonus = 1.0f;
    float zeroDayXpBonus = 1.5f;
    int anomalyChance = 25;       // Percent of terminals with a Wild Wasteland anomaly.
    int forceAnomaly = 0;         // Testing or a favourite: 1-6 gives every terminal this anomaly, perk or not.
    hints::AnomalyWeights anomalyWeights = hints::kAnomalyWeights;
    int arcadeChance = 25;        // Percent of terminals with an arcade game.
    bool arcadeChanceFromScience = false;  // The chance is the player's Science (0-100) instead.
    bool rawMouse = true;
    float mouseSensitivity = 1.0f;
    bool sectorRawMouse = true;
    float sectorMouseSensitivity = 1.f;
    float sectorShake = 1.f;
    float arcadeVolume = 1.0f;
    float arcadeShake = 1.0f;
    int pongPoints = 3;
    hints::ArcadeWeights arcadeWeights = hints::kArcadeWeights;
    std::array<int, 6> sectorBossWeights{1, 1, 1, 1, 1, 1};
    int sectorBossStart = 0;     // 0 plays waves, -1 uses the lock, 1..5 selects a boss difficulty.
    int forceSectorBoss = 0;      // 0 rolls by weights, 1 sentry, 2 hive, 3 coil, 4 raster, 5 glitch, 6 arachnid.
    int forceArcade = 0;          // Testing or a favourite game: 1 pong, 2 decryption, 3 Sector Zero, 4 Lucky 21, 5 Feral Horde, 6 Helios, 7 Bankshot.
    int forceHordeWeapon = 0;     // 0 rolls by terminal + Luck, 1-14 forces a weapon.
    bool hordeRandomWeapon = false;  // 1 rolls a fresh random weapon every round (still Luck-weighted).
    float bugXpBonus = 0.5f;
    int ghostDurationMs = 900;
    std::string lettersText = "Letters shown.";
    std::string attemptsText = "Attempts +%d.";
    std::string experienceText = "2x Hacking XP";
    std::string luckyJackpotText = "JACKPOT!";
    std::string luckyXpText = "+%d% Hack XP";
    std::string luckyBreakText = "LUCKY BREAK!";
    std::string luckySmallText = "SMALL WIN!";
    std::string snakeEyesText = "SNAKE EYES.";
    // The sarcastic terminal (Wild Wasteland) picks one line of a list at random.
    std::vector<std::string> quipMissTexts{
        "NICE TRY.", "ROBCO LOGGED THAT.", "A GECKO WOULD GUESS BETTER.", "DENIED. ASK MR. HOUSE.",
        "NOT EVEN WARM, SMOOTHSKIN.", "ERROR 7: USER IS GUESSING.", "VAULT-TEC IS NOT IMPRESSED.",
        "WRONG. HAVE A NUKA-COLA."};
    std::vector<std::string> quipLastTryTexts{
        "SWEATING YET?", "ONE MORE AND I LOCK UP.", "SECURITY BOTS ON STANDBY.", "PRAY TO ATOM, COURIER.",
        "I HEAR YOUR GEIGER CLICK.", "CAZADORS HAVE BETTER ODDS.", "LAST TRY. NO PRESSURE."};
    std::vector<std::string> quipWinTexts{
        "FINE. COME IN.", "MR. HOUSE WILL HEAR OF THIS.", "ROBCO SALUTES YOU. BARELY.", "HANDS OFF MY HOLOTAPES.",
        "WELCOME, OVERSEER. NOT.", "YOU BEAT THE HOUSE. ONCE.", "OKAY, YOU'RE IN. HAPPY?", "NCR COULD USE YOU."};
    std::string hashVowelsText = "VOWELS: %d";
    std::string hashFirstAmText = "FIRST: A-M";
    std::string hashFirstNzText = "FIRST: N-Z";
    std::string hashDupesYesText = "DUPES: YES";
    std::string hashDupesNoText = "DUPES: NO";
    std::string hashColLeftText = "COLUMN: LEFT";
    std::string hashColRightText = "COLUMN: RIGHT";
    std::string peekText = "MEM[%d]='%c'";
    std::string peekPurgedText = "PURGED.";
    std::string overclockText = "OVERCLOCK: -%d";
    std::string zeroDayText = "ZERO-DAY ARMED.";
    std::string zeroDayXpText = "1 TRY: +%d% XP";
    std::string bugSquashedText = "BUG SQUASHED.";
    std::string eyesClickedText = "STOP STARING.";
    std::string ufoClickedText = "UFO ACTIVITY";
    std::string matrixText = "FOLLOW THE WHITE RABBIT.";
    std::string pongStartText = "PONG! FIRST TO %d.";
    std::string pongScoreText = "YOU %d : %d CPU";
    std::string pongWinText = "YOU WIN.";
    std::string pongLoseText = "GAME OVER.";
    std::string cardStartText = "LUCKY 21. FIRST TO 3.";
    std::string cardWinText = "HOUSE BROKEN";
    std::string cardLoseText = "HOUSE WINS";
    std::string sectorStartText = "SECTOR ZERO. MOVE TO AIM.";
    std::string sectorBossText = "BREAK DEFENSE!";
    std::string sectorWinText = "SECTOR CLEAR";
    std::string sectorLoseText = "LINK LOST";
    std::string decryptStartText = "FIREWALL UP. DODGE!";
    std::string decryptProgressText = "DECRYPTING: %d%";
    std::string decryptHitText = "SHIELDS: %d";
    std::string decryptWinText = "ACCESS GRANTED.";
    std::string decryptLoseText = "DECRYPTION FAILED.";
    std::string heliosStartText = "LINK IN TO OUT. CLICK TO TURN.";
    std::string heliosRepairText = "REPAIR: %d FIXED";
    std::string heliosWinText = "GRID ONLINE";
    std::string heliosLoseText = "OVERHEATED";
    std::string bankshotStartText = "AIM AND CLICK. CLEAR 3 ROOMS.";
    std::string bankshotPer9Text = "PER 9: SHORT BANK";
    std::string bankshotPer10Text = "PER 10: BANK OPTICS";
    std::string bankshotIntText = "INT %d: +1 BOUNCE";
    std::string bankshotLuckText = "LCK %d: %d% HE SHOT";
    std::string bankshotWinText = "FIREWALL DOWN";
    std::string bankshotLoseText = "OUT OF SHOTS";
    std::string hordeStartText = "FERAL HORDE. WASD + MOUSE.";
    std::string hordePadText = "LS MOVE. RS AIM.";
    std::string hordeWinText = "HORDE CLEARED";
    std::string hordeLoseText = "OVERRUN";
    std::vector<std::string> ghostTexts{"HELP", "GARY?", "ITS COLD", "LET ME OUT", "BEHIND YOU"};
};

constexpr std::size_t kGhostTexts = 8;  // sWwGhost1 to sWwGhost8.
constexpr std::size_t kQuipTexts = 12;  // sWwQuipMiss1 to sWwQuipMiss12, and the same for LastTry and Win.
constexpr unsigned kCascadeMs = 800;    // The UFO's sweep down the screen.

constexpr float kSmileyXpBonus = 1.0f;  // ($_$): one more stock reward.

extern Config config;
void LoadConfig();
void RefreshArcadeSettings();

} // namespace sth
