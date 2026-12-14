#include "Runtime.h"

namespace sth {

Config config;

bool ReadFlag(const char* path, const char* key, bool fallback)
{
    return GetPrivateProfileIntA("Features", key, fallback ? 1 : 0, path) != 0;
}

float ReadNumber(const char* path, const char* section, const char* key, float fallback,
                 float low, float high)
{
    char text[32] = {};
    GetPrivateProfileStringA(section, key, "", text, sizeof(text), path);
    char* end = nullptr;
    const float value = std::strtof(text, &end);
    if (!text[0] || end == text || !std::isfinite(value)) return fallback;
    return value < low ? low : value > high ? high : value;
}

// "55,45,0,0": numbers in order; the ones missing keep their value.
template <class Array>
void ReadList(const char* path, const char* section, const char* key, Array& values, int low, int high)
{
    char text[64] = {};
    GetPrivateProfileStringA(section, key, "", text, sizeof(text), path);
    const char* at = text;
    for (std::size_t index = 0; index < values.size() && *at; ++index) {
        char* end = nullptr;
        const long value = std::strtol(at, &end, 10);
        if (end == at) break;
        values[index] = value < low ? low : value > high ? high : static_cast<int>(value);
        at = end;
        while (*at == ',' || *at == ' ') ++at;
    }
}

// Read these keys only when a new board is rolled. Changing a testing
// override between terminals should never swap a token during a round.
static std::string iniPath;

void RefreshArcadeSettings()
{
    if (iniPath.empty()) return;
    const auto path = iniPath.c_str();
    const Config defaults;
    config.forceAnomaly = static_cast<int>(ReadNumber(path, "WildWasteland", "iForceAnomaly", 0, 0,
                                                      static_cast<float>(hints::kAnomalyKinds)));
    config.arcadeGames = ReadFlag(path, "bArcadeGames", defaults.arcadeGames);
    config.directArcade = GetPrivateProfileIntA("Arcade", "bDirectLaunch", 0, path) != 0;
    config.arcadeChance = static_cast<int>(ReadNumber(path, "Arcade", "iChancePercent",
                                                      static_cast<float>(defaults.arcadeChance), 0, 100));
    config.arcadeChanceFromScience = GetPrivateProfileIntA("Arcade", "bArcadeChanceEqualsScience",
                                                           defaults.arcadeChanceFromScience ? 1 : 0, path) != 0;
    config.arcadeWeights = defaults.arcadeWeights;
    ReadList(path, "WildWasteland", "sArcadeWeights", config.arcadeWeights, 0, 1000);
    ReadList(path, "Arcade", "sArcadeWeights", config.arcadeWeights, 0, 1000);
    const int legacyForceArcade = static_cast<int>(ReadNumber(path, "WildWasteland", "iForceArcade", 0, 0,
                                                              static_cast<float>(hints::kArcadeGames)));
    config.forceArcade = static_cast<int>(ReadNumber(path, "Arcade", "iForceArcade",
                                                     static_cast<float>(legacyForceArcade), 0,
                                                     static_cast<float>(hints::kArcadeGames)));
    config.sectorBossWeights = defaults.sectorBossWeights;
    ReadList(path, "Arcade", "sSectorBossWeights", config.sectorBossWeights, 0, 1000);
    const int legacyForceBoss = static_cast<int>(ReadNumber(path, "WildWasteland", "iForceSectorBoss", 0, 0, 6));
    config.forceSectorBoss = static_cast<int>(ReadNumber(path, "Arcade", "iForceSectorBoss",
                                                         static_cast<float>(legacyForceBoss), 0, 6));
    config.sectorBossStart = static_cast<int>(ReadNumber(path, "Arcade", "iSectorBossStart", 0, -1, 5));
    config.forceHordeWeapon = static_cast<int>(ReadNumber(path, "Arcade", "iForceHordeWeapon", 0, 0,
                                                          static_cast<float>(horde::kWeaponCount)));
    config.hordeRandomWeapon = GetPrivateProfileIntA("Arcade", "bHordeRandomWeapon",
                                                     defaults.hordeRandomWeapon ? 1 : 0, path) != 0;
    config.rawMouse = ReadNumber(path, "Arcade", "bRawMouse", 1, 0, 1) == 1;
    config.mouseSensitivity = ReadNumber(path, "Arcade", "fMouseSensitivity", 1.0f, 0.05f, 8.0f);
    config.sectorRawMouse = ReadNumber(path, "Arcade", "bSectorRawMouse", config.rawMouse, 0, 1) == 1;
    config.sectorMouseSensitivity = ReadNumber(path, "Arcade", "fSectorMouseSensitivity",
                                                config.mouseSensitivity, .05f, 8.f);
    config.arcadeVolume = ReadNumber(path, "Arcade", "fArcadeVolume", 1.0f, 0.0f, 1.0f);
    config.arcadeShake = ReadNumber(path, "Arcade", "fArcadeShake", 1.0f, 0.0f, 1.5f);
    config.sectorShake = ReadNumber(path, "Arcade", "fSectorShake", config.arcadeShake, 0.f, 1.5f);
    const int legacyPong = static_cast<int>(ReadNumber(path, "WildWasteland", "iPongPoints",
                                                       static_cast<float>(defaults.pongPoints), 1, 9));
    config.pongPoints = static_cast<int>(ReadNumber(path, "Arcade", "iPongPoints", static_cast<float>(legacyPong), 1, 9));
}

void LoadConfig()
{
    HMODULE module = nullptr;
    char path[MAX_PATH] = {};
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&LoadConfig), &module) ||
        !GetModuleFileNameA(module, path, MAX_PATH)) {
        return;
    }
    char* dot = std::strrchr(path, '.');
    if (!dot || std::strlen(dot) != 4) return;
    std::memcpy(dot, ".ini", 4);
    iniPath = path;

    const Config defaults;
    config.scienceBrackets = ReadFlag(path, "bScienceBrackets", defaults.scienceBrackets);
    config.dimRejected = ReadFlag(path, "bDimRejectedWords", defaults.dimRejected);
    config.dimJunk = ReadFlag(path, "bDimJunk", defaults.dimJunk);
    config.smileys = ReadFlag(path, "bSmileys", defaults.smileys);
    config.junk = ReadNumber(path, "Look", "fJunkBrightness", defaults.junk, 0.1f, 1.0f);
    config.rejected = ReadNumber(path, "Look", "fRejectedBrightness", defaults.rejected, 0.1f, 1.0f);
    config.tokenLook = static_cast<hints::TokenLook>(static_cast<int>(ReadNumber(
        path, "Look", "iTokenColors", static_cast<float>(defaults.tokenLook), 0, 2)));
    config.calmTint = ReadNumber(path, "Look", "fCalmTint", defaults.calmTint, 0.0f, 1.0f);
    config.breathing = ReadFlag(path, "bBreathingBrackets", defaults.breathing);
    config.grimaces = ReadFlag(path, "bSmileyGrimaces", defaults.grimaces);
    config.luckySlots = ReadFlag(path, "bLuckySlots", defaults.luckySlots);
    config.wildWasteland = ReadFlag(path, "bWildWasteland", defaults.wildWasteland);
    config.arcadeGames = ReadFlag(path, "bArcadeGames", defaults.arcadeGames);
    config.smileyMaxIntelligence = static_cast<int>(ReadNumber(
        path, "Smileys", "iMaxIntelligence", static_cast<float>(defaults.smileyMaxIntelligence), 0, 10));
    constexpr const char* weightKeys[hints::kSmileyKinds] = {
        "iWeightDuds", "iWeightLetters", "iWeightAttempts", "iWeightExperience", "iWeightJackpot"};
    for (std::size_t kind = 0; kind < hints::kSmileyKinds; ++kind) {
        config.weights[kind] = static_cast<int>(ReadNumber(
            path, "Smileys", weightKeys[kind], static_cast<float>(defaults.weights[kind]), 0, 1000));
    }
    config.logWidth = static_cast<int>(ReadNumber(
        path, "Text", "iLogWidth", static_cast<float>(defaults.logWidth), 4, 40));
    config.maxBonusXp = ReadNumber(path, "Balance", "fMaxBonusXpMultiplier", defaults.maxBonusXp, 0, 10);

    constexpr const char* chanceKeys[3] = {"iChanceLuck8", "iChanceLuck9", "iChanceLuck10"};
    for (std::size_t tier = 0; tier < 3; ++tier) {
        config.luckyChances[tier] = static_cast<int>(ReadNumber(
            path, "Luck", chanceKeys[tier], static_cast<float>(defaults.luckyChances[tier]), 0, 100));
    }
    constexpr const char* outcomeKeys[hints::kLuckyOutcomes] = {
        "iWeightJackpotXp", "iWeightLuckyBreak", "iWeightSmallWin", "iWeightSnakeEyes"};
    for (std::size_t outcome = 0; outcome < hints::kLuckyOutcomes; ++outcome) {
        config.luckyWeights[outcome] = static_cast<int>(ReadNumber(
            path, "Luck", outcomeKeys[outcome], static_cast<float>(defaults.luckyWeights[outcome]), 0, 1000));
    }
    config.jackpotXpBonus = ReadNumber(path, "Luck", "fJackpotXpBonus", defaults.jackpotXpBonus, 0, 10);
    config.anomalyChance = static_cast<int>(ReadNumber(
        path, "WildWasteland", "iChancePercent", static_cast<float>(defaults.anomalyChance), 0, 100));
    config.bugXpBonus = ReadNumber(path, "WildWasteland", "fBugXpBonus", defaults.bugXpBonus, 0, 10);
    config.ghostDurationMs = static_cast<int>(ReadNumber(
        path, "WildWasteland", "iGhostDurationMs", static_cast<float>(defaults.ghostDurationMs), 100, 10000));

    config.exploits = ReadFlag(path, "bExploits", defaults.exploits);
    const auto readInt = [&](const char* section, const char* key, int fallback, int low, int high) {
        return static_cast<int>(ReadNumber(path, section, key, static_cast<float>(fallback),
                                           static_cast<float>(low), static_cast<float>(high)));
    };
    const auto readList = [&](const char* section, const char* key, auto& values, int low, int high) {
        ReadList(path, section, key, values, low, high);
    };
    config.exploitMinimums.hashPeek = readInt("HighIntelligence", "iMinIntHashPeek", defaults.exploitMinimums.hashPeek, 0, 11);
    config.exploitMinimums.overclock = readInt("HighIntelligence", "iMinIntOverclock", defaults.exploitMinimums.overclock, 0, 11);
    config.exploitMinimums.zeroDay = readInt("HighIntelligence", "iMinIntZeroDay", defaults.exploitMinimums.zeroDay, 0, 11);
    constexpr const char* tierKeys[3] = {"sWeightsInt8", "sWeightsInt9", "sWeightsInt10"};
    for (std::size_t tier = 0; tier < 3; ++tier) readList("HighIntelligence", tierKeys[tier], config.exploitTiers[tier], 0, 1000);

    config.limitStockBrackets = GetPrivateProfileIntA("Balance", "bLimitStockBrackets", defaults.limitStockBrackets ? 1 : 0, path) != 0;
    {
        char text[64] = {};
        GetPrivateProfileStringA("Balance", "sStockBrackets", "", text, sizeof(text), path);
        config.bracketCaps = hints::ParseBracketCaps(text, defaults.bracketCaps);
    }
    constexpr const char* moodKeys[3] = {"sEyesPassword", "sEyesClose", "sEyesOther"};
    for (std::size_t kind = 0; kind < 3; ++kind) readList("WildWasteland", moodKeys[kind], config.eyes.byClass[kind], 0, 1000);
    readList("WildWasteland", "sEyesHonestLuck", config.eyes.honestByLuck, 0, 100);
    readList("WildWasteland", "sAnomalyWeights", config.anomalyWeights, 0, 1000);
    RefreshArcadeSettings();
    config.riskMinLiveWords = readInt("HighIntelligence", "iRiskMinLiveWords", defaults.riskMinLiveWords, 1, 30);
    config.peekDurationMs = readInt("HighIntelligence", "iPeekDurationMs", defaults.peekDurationMs, 200, 60000);
    config.overclockXpBonus = ReadNumber(path, "HighIntelligence", "fOverclockXpBonus", defaults.overclockXpBonus, 0, 10);
    config.zeroDayXpBonus = ReadNumber(path, "HighIntelligence", "fZeroDayXpBonus", defaults.zeroDayXpBonus, 0, 10);

    const auto readText = [&](const char* key, std::string& value) {
        char text[128] = {};
        GetPrivateProfileStringA("Text", key, "", text, sizeof(text), path);
        if (text[0]) value = text;
    };
    readText("sLetters", config.lettersText);
    readText("sAttempts", config.attemptsText);
    readText("sExperience", config.experienceText);
    readText("sLuckyJackpot", config.luckyJackpotText);
    readText("sLuckyXp", config.luckyXpText);
    readText("sLuckyBreak", config.luckyBreakText);
    readText("sLuckySmallWin", config.luckySmallText);
    readText("sLuckySnakeEyes", config.snakeEyesText);
    // Any line of a quip list in the file replaces that whole list; the old single key counts too.
    const auto readQuips = [&](const std::string& key, std::vector<std::string>& values) {
        std::vector<std::string> lines;
        for (std::size_t index = 0; index <= kQuipTexts; ++index) {
            std::string text;
            readText((index ? key + std::to_string(index) : key).c_str(), text);
            if (!text.empty()) lines.push_back(text);
        }
        if (!lines.empty()) values = lines;
    };
    readQuips("sWwQuipMiss", config.quipMissTexts);
    readQuips("sWwQuipLastTry", config.quipLastTryTexts);
    readQuips("sWwQuipWin", config.quipWinTexts);
    readText("sHashVowels", config.hashVowelsText);
    readText("sHashFirstAM", config.hashFirstAmText);
    readText("sHashFirstNZ", config.hashFirstNzText);
    readText("sHashDupesYes", config.hashDupesYesText);
    readText("sHashDupesNo", config.hashDupesNoText);
    readText("sHashColLeft", config.hashColLeftText);
    readText("sHashColRight", config.hashColRightText);
    readText("sPeekFormat", config.peekText);
    readText("sPeekPurged", config.peekPurgedText);
    readText("sOverclock", config.overclockText);
    readText("sZeroDay", config.zeroDayText);
    readText("sZeroDayXp", config.zeroDayXpText);
    readText("sWwBugSquashed", config.bugSquashedText);
    readText("sWwEyesClicked", config.eyesClickedText);
    readText("sWwUfoClicked", config.ufoClickedText);
    {
        // Unlike the other lines, an empty sWwMatrix= means no line after the Matrix.
        char text[128] = {};
        GetPrivateProfileStringA("Text", "sWwMatrix", "\x01", text, sizeof(text), path);
        if (text[0] != '\x01') config.matrixText = text;
    }
    readText("sPauseKey", config.pauseKeyText);
    readText("sPausePad", config.pausePadText);
    readText("sIntroKeys", config.intro.keys);
    readText("sIntroPad", config.intro.pad);
    readText("sPlay", config.intro.play);
    readText("sIntroWin", config.intro.win);
    readText("sIntroReturn", config.intro.back);
    // The v33 default described the old rule. Keep custom translations.
    if (config.intro.back == "KEEP ATTEMPTS. NO ARCADE RETRY.") config.intro.back = defaults.intro.back;
    readText("sIntroExit", config.intro.exit);
    readText("sIntroCaps", config.intro.caps);
    readText("sIntroSectorBossGoal", config.intro.sectorBossGoal);
    for (auto& rule : config.intro.rules) {
        const auto prefix = std::string("sIntro") + rule.key;
        readText((prefix + "Goal").c_str(), rule.goal);
        readText((prefix + "Tip").c_str(), rule.tip);
        readText((prefix + "Mouse").c_str(), rule.mouse);
        readText((prefix + "Pad").c_str(), rule.pad);
    }
    readText("sPaused", config.pauseText[0]);
    readText("sResume", config.pauseText[1]);
    readText("sReturnToWords", config.pauseText[2]);
    readText("sExitTerminal", config.pauseText[3]);
    readText("sTokenSpent", config.pauseText[4]);
    readText("sWwPongStart", config.pongStartText);
    readText("sWwPongScore", config.pongScoreText);
    readText("sWwPongWin", config.pongWinText);
    readText("sWwPongLose", config.pongLoseText);
    readText("sLucky21Start", config.cardStartText);
    readText("sLucky21Win", config.cardWinText);
    readText("sLucky21Lose", config.cardLoseText);
    readText("sWwSectorStart", config.sectorStartText);
    readText("sWwSectorBoss", config.sectorBossText);
    readText("sWwSectorWin", config.sectorWinText);
    readText("sWwSectorLose", config.sectorLoseText);
    readText("sWwDecryptStart", config.decryptStartText);
    readText("sWwDecryptProgress", config.decryptProgressText);
    readText("sWwDecryptHit", config.decryptHitText);
    readText("sWwDecryptWin", config.decryptWinText);
    readText("sWwDecryptLose", config.decryptLoseText);
    readText("sHeliosStart", config.heliosStartText);
    readText("sHeliosRepair", config.heliosRepairText);
    readText("sHeliosWin", config.heliosWinText);
    readText("sHeliosLose", config.heliosLoseText);
    readText("sBankshotStart", config.bankshotStartText);
    readText("sBankshotPer9", config.bankshotPer9Text);
    readText("sBankshotPer10", config.bankshotPer10Text);
    readText("sBankshotInt", config.bankshotIntText);
    readText("sBankshotLuck", config.bankshotLuckText);
    readText("sBankshotWin", config.bankshotWinText);
    readText("sBankshotLose", config.bankshotLoseText);
    readText("sHordeStart", config.hordeStartText);
    readText("sHordePad", config.hordePadText);
    readText("sHordeWin", config.hordeWinText);
    readText("sHordeLose", config.hordeLoseText);
    // Any sWwGhost line in the file replaces the whole default list.
    std::vector<std::string> ghosts;
    for (std::size_t index = 1; index <= kGhostTexts; ++index) {
        std::string text;
        readText(("sWwGhost" + std::to_string(index)).c_str(), text);
        if (!text.empty()) ghosts.push_back(text);
    }
    if (!ghosts.empty()) config.ghostTexts = ghosts;
}

} // namespace sth
