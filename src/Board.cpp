#include "Runtime.h"

namespace sth {

Planting planting;

hints::Positions UsedBonuses(const Menu* menu)
{
    hints::Positions used;
    auto node = Read<const BonusNode*>(menu, kUsedBonusesOffset);
    for (std::size_t count = 0; node && count < hints::kSlots; ++count, node = node->next) {
        if (node->value < hints::kSlots) used.set(node->value);
    }
    return used;
}

bool IsRowText(std::string_view text)
{
    return text.size() == hints::kAddressPrefix + hints::kCharsPerRow && text.substr(0, 2) == "0x" &&
           text[6] == ' ';
}

// The field line of a row, with its text tile checked against the place MakePasswordFile gave it.
void* GridLine(const Menu* menu, std::size_t row, Tile** tileOut)
{
    const auto parent = Read<const Tile*>(menu, kPasswordRectOffset);
    const auto line = Read<void*>(menu, kFirstGridLineOffset + row * sizeof(void*));
    if (!line) return nullptr;
    const auto tile = Read<Tile*>(line, kLineTextTileOffset);
    if (!tile || Read<const Tile*>(tile, 0x28) != parent ||
        GetFloat(tile, kListIndex) != static_cast<float>(row % hints::kRowsPerColumn) ||
        GetFloat(tile, kColumn) != static_cast<float>(row / hints::kRowsPerColumn)) {
        return nullptr;
    }
    if (tileOut) *tileOut = tile;
    return line;
}

bool ReadBoard(const Menu* menu, std::array<Tile*, hints::kRows>& rows, hints::Board& board)
{
    for (std::size_t row = 0; row < rows.size(); ++row) {
        Tile* tile = nullptr;
        if (!GridLine(menu, row, &tile)) return false;

        const auto value = FindValue(tile, kString);
        const std::string_view text = value && value->string ? value->string : "";
        if (!IsRowText(text)) return false;
        rows[row] = tile;
        board[row] = text.substr(hints::kAddressPrefix);
    }
    return true;
}

// The terminal reference's form ID; 0 when there is none (then choices are random).
std::uint32_t TerminalFormId(const Menu* menu)
{
    const auto terminal = Read<const void*>(menu, kTerminalRefOffset);
    return terminal ? Read<std::uint32_t>(terminal, kFormIdOffset) : 0;
}

bool HasWildWasteland()
{
    const auto player = *reinterpret_cast<void* const*>(kPlayer);
    if (!player) return false;
    const auto perk = reinterpret_cast<void* (__cdecl*)(std::uint32_t)>(kLookupFormById)(kPerkWildWasteland);
    if (!perk || Read<std::uint8_t>(perk, kFormTypeOffset) != kFormTypePerk) return false;
    using GetPerkRank = std::uint8_t (__thiscall*)(void*, void*, bool);
    const auto getRank = Read<GetPerkRank>(Read<const void*>(player, 0), kGetPerkRankSlot);
    return InImage(reinterpret_cast<const void*>(getRank)) && getRank(player, perk, false) > 0;
}

// The smiley kind this field gets, Count for none.
hints::TokenKind SmileyKindFor(const Menu* menu)
{
    if (!config.smileys || ActorValue(kIntelligenceActorValue) > config.smileyMaxIntelligence) {
        return hints::TokenKind::Count;
    }
    // The terminal decides the face, so walking out and back in never changes it.
    const auto formId = TerminalFormId(menu);
    return formId ? hints::KindForTerminal(config.weights, formId) : hints::DrawSmileyKind(config.weights, Random);
}

// The exploit this field gets at high Intelligence, Count for none.
hints::TokenKind ExploitKindFor(const Menu* menu)
{
    if (!config.exploits) return hints::TokenKind::Count;
    const auto weights = hints::ExploitWeightsFor(ActorValue(kIntelligenceActorValue), config.exploitTiers,
                                                  config.exploitMinimums);
    const auto formId = TerminalFormId(menu);
    return formId ? hints::ExploitForTerminal(weights, formId) : hints::DrawExploit(weights, Random);
}

bool LayerFileThere()
{
    const auto attributes = GetFileAttributesA(kLayerFile);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

// The Wild Wasteland anomaly of this terminal: the testing override, else by the terminal's form
// ID when the player has the perk.
hints::Anomaly AnomalyFor(const Menu* menu)
{
    if (!config.wildWasteland || !stockDoClick) return hints::Anomaly::None;
    auto anomaly = hints::Anomaly::None;
    if (config.forceAnomaly) {
        anomaly = static_cast<hints::Anomaly>(config.forceAnomaly);
    } else if (HasWildWasteland()) {
        const auto formId = TerminalFormId(menu);
        if (formId) anomaly = hints::AnomalyForTerminal(config.anomalyChance, config.anomalyWeights, formId);
    }
    // Whole-screen shows need the DoIdle hook, or the stock word would show through them.
    if (anomaly == hints::Anomaly::Matrix && !stockDoIdle) return hints::Anomaly::None;
    return anomaly;
}

// Which arcade game this terminal has: the testing override, else by the terminal's form ID.
hints::ArcadeGame ArcadeGameFor(const Menu* menu)
{
    if (config.forceArcade) return static_cast<hints::ArcadeGame>(config.forceArcade - 1);
    const auto formId = TerminalFormId(menu);
    if (formId) return hints::ArcadeGameForTerminal(config.arcadeWeights, formId);
    const auto index = hints::DrawWeighted(config.arcadeWeights, Random);
    return index < hints::kArcadeGames ? static_cast<hints::ArcadeGame>(index) : hints::ArcadeGame::Pong;
}

// Snapshot the INI once per board, including when the intro is skipped.
// A direct game needs neither a free junk slot nor the colour shader.
void PrepareBoard(const Menu* menu)
{
    if (planting.menu != menu || (planting.tried && Read<unsigned>(menu, kStageOffset) == kStageIntro))
        planting = {menu};
    if (planting.anomalyKnown) return;
    RefreshArcadeSettings();
    planting.anomaly = AnomalyFor(menu);
    planting.anomalyKnown = true;
    if (DirectPlay(config.arcadeGames, config.directArcade, config.forceArcade, config.arcadeWeights) &&
        stockDoClick && stockDoIdle && LayerFileThere())
        planting.direct = hints::ArcadeToken(ArcadeGameFor(menu));
}

// Arcade token for this terminal (independent of Wild Wasteland), Count for none.
hints::TokenKind ArcadeTokenFor(const Menu* menu)
{
    if (!config.arcadeGames || !stockDoClick || !stockDoIdle || !LayerFileThere()) {
        return hints::TokenKind::Count;
    }
    if (config.forceArcade) {
        return hints::ArcadeToken(static_cast<hints::ArcadeGame>(config.forceArcade - 1));
    }
    // With bArcadeChanceEqualsScience the player's Science (counting effects) is the chance: the
    // per-terminal roll stays the same, so more Science only ever adds terminals with a game.
    const int chance = config.arcadeChanceFromScience
                           ? std::clamp(static_cast<int>(ActorValue(kScienceActorValue)), 0, 100)
                           : config.arcadeChance;
    if (chance <= 0 || !hints::AnyArcadeWeight(config.arcadeWeights)) {
        return hints::TokenKind::Count;
    }
    const auto formId = TerminalFormId(menu);
    const bool present = formId ? hints::ArcadeForTerminal(chance, formId)
                                : static_cast<int>(Random(100)) < chance;
    return present ? hints::ArcadeToken(ArcadeGameFor(menu)) : hints::TokenKind::Count;
}

bool WantsLuckySlot(const Menu* menu)
{
    if (!config.luckySlots) return false;
    const int chance = hints::LuckyChance(config.luckyChances, ActorValue(kLuckActorValue));
    const auto formId = TerminalFormId(menu);
    return formId ? hints::LuckyForTerminal(chance, formId) : static_cast<int>(Random(100)) < chance;
}

// The terminal's lock level, 0 (Very Easy) to 4 (Very Hard); -1 when there is no terminal.
int LockLevel(const Menu* menu)
{
    const auto terminal = Read<const void*>(menu, kTerminalOffset);
    const auto reference = Read<const void*>(menu, kTerminalRefOffset);
    if (!terminal || !reference) return -1;
    return CallThis<int>(kHackDifficulty, terminal, reference);
}

// How many stock bracket pairs this field keeps; kSlots for all.
std::size_t StockBracketCap(const Menu* menu)
{
    if (!config.limitStockBrackets) return hints::kSlots;
    const int level = LockLevel(menu);
    if (level < 0 || level >= static_cast<int>(hints::kLockLevels)) return hints::kSlots;
    const auto formId = TerminalFormId(menu);
    return formId ? hints::CapForTerminal(config.bracketCaps, level, formId)
                  : hints::DrawCap(config.bracketCaps, level, Random);
}

// Thins the stock brackets and writes tokens into the text each field line is about to type out,
// once per field. Only a field none of whose lines has started typing is used, so no glyph ever
// changes on screen. A field that is not built yet is tried again on the next frame.
void PlantTokens(const Menu* menu)
{
    PrepareBoard(menu);
    // Without the click hook a token would only be a stock bracket, and without per-glyph
    // colour nobody could tell it from one.
    const bool tokensWork = stockDoClick && shaderSwap.mode != ColorMode::AlphaOnly;
    const auto smiley = tokensWork ? SmileyKindFor(menu) : hints::TokenKind::Count;
    // Smileys come at low Intelligence, exploits at high; a field never gets both.
    const auto exploit = tokensWork && smiley == hints::TokenKind::Count ? ExploitKindFor(menu) : hints::TokenKind::Count;
    const bool lucky = tokensWork && WantsLuckySlot(menu);
    const auto anomaly = tokensWork ? hints::AnomalyToken(planting.anomaly) : hints::TokenKind::Count;
    const bool direct = planting.direct != hints::TokenKind::Count;
    const auto arcade = !tokensWork ? hints::TokenKind::Count : direct ? planting.direct : ArcadeTokenFor(menu);
    const auto cap = StockBracketCap(menu);
    if (smiley == hints::TokenKind::Count && exploit == hints::TokenKind::Count && !lucky &&
        anomaly == hints::TokenKind::Count && arcade == hints::TokenKind::Count && cap == hints::kSlots) {
        planting.tried = true;
        return;
    }

    std::array<char*, hints::kRows> texts{};
    hints::Snapshot field{};
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        const auto line = GridLine(menu, row);
        if (!line) return;
        const auto text = Read<char*>(line, kLineTextOffset);
        if (!text || Read<std::uint16_t>(line, kLineLengthOffset) != std::strlen(text) || !IsRowText(text)) {
            return;
        }
        const auto displayed = Read<const char*>(line, kLineDisplayedOffset);
        if (!displayed || displayed[0] || Read<bool>(line, kLineTypedOffset)) {
            planting.tried = true;  // Already on screen: leave this field alone.
            return;
        }
        texts[row] = text;
        std::memcpy(field.data() + row * hints::kCharsPerRow, text + hints::kAddressPrefix,
                    hints::kCharsPerRow);
    }

    planting.tried = true;
    planting.firstLine = Read<const void*>(menu, kFirstGridLineOffset);
    // First the stock pairs, so the tokens find room among the junk this frees.
    if (cap != hints::kSlots) hints::ThinBrackets(field, cap, Random);
    hints::Positions taken;
    planting.tokens.clear();
    const auto plant = [&](hints::TokenKind kind) {
        for (const auto& token : hints::PlantToken(field, kind, taken, Random)) planting.tokens.push_back(token);
    };
    // Reserve the selected game's token first on direct launch. Returning
    // from its intro reveals it without another roll or any row edits.
    if (direct) plant(arcade);
    plant(smiley);
    plant(exploit);
    if (lucky) plant(hints::TokenKind::Lucky);
    const auto bare = field;
    for (const auto& token : hints::PlantToken(field, anomaly, taken, Random)) {
        planting.tokens.push_back(token);
        if (token.kind == hints::TokenKind::Bug) planting.bugUnder.assign(bare.data() + token.start, hints::LengthOf(token.kind));
    }
    if (!direct) plant(arcade);
    for (std::size_t row = 0; row < hints::kRows; ++row) {
        std::memcpy(texts[row] + hints::kAddressPrefix, field.data() + row * hints::kCharsPerRow, hints::kCharsPerRow);
    }
}

// The password, only when it is a word of the right length that is really on the field.
std::string ReadPassword(const Menu* menu, const hints::Snapshot& field)
{
    const auto length = Read<unsigned>(menu, kWordLengthOffset);
    const auto password = Read<const char*>(menu, kPasswordOffset);
    if (!password || length < 2 || length > hints::kCharsPerRow) return {};
    for (unsigned index = 0; index < length; ++index) {
        if (!hints::IsLetter(password[index])) return {};
    }
    if (password[length]) return {};
    const std::string word(password, length);
    return hints::WordPositions(field, word).any() ? word : std::string{};
}

void ObserveGuesses(const Menu* menu)
{
    const auto attempts = Read<unsigned>(menu, kAttemptsOffset);
    const auto tail = Read<const LogNode*>(menu, kLogTailOffset);
    if (attempts < session.attempts) {
        const auto wordLength = Read<unsigned>(menu, kWordLengthOffset);
        for (auto line = tail; line && line != session.logTail; line = line->previous) {
            if (!line->value) continue;
            const auto guess = hints::LoggedGuess(GetString(line->value), wordLength);
            if (!guess.empty()) session.rejected |= hints::WordPositions(session.originalBoard, guess);
        }
    }
    session.attempts = attempts;
    session.logTail = tail;
}

} // namespace sth
