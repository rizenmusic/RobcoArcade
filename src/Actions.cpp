#include "Runtime.h"

namespace sth {

// Whether OVERCLOCK and ZERO-DAY can be used now: two or more attempts, enough live words.
bool RiskArmed(const Menu* menu)
{
    std::array<Tile*, hints::kRows> rows{};
    hints::Board board{};
    if (!ReadBoard(menu, rows, board)) return false;
    const auto words = hints::LiveWords(hints::CopyBoard(board), Read<unsigned>(menu, kWordLengthOffset), session.rejected);
    return hints::RiskArmed(Read<unsigned>(menu, kAttemptsOffset), words,
                            static_cast<std::size_t>(config.riskMinLiveWords));
}

// The live token the click lands on, the way the engine finds a bracket: the row of the target
// tile and the glyph under the cursor. -1 for anything else.
int TokenAt(const Menu* menu, const Tile* target)
{
    if (session.menu != menu || !session.firstRow || session.tokens.empty() || !target ||
        Read<unsigned>(menu, kStageOffset) != kStageInGame ||
        Read<unsigned>(menu, kWordsRemainingOffset) <= 1 ||  // The stock "Entry denied".
        Read<const Tile*>(target, kTileParentOffset) != Read<const Tile*>(menu, kPasswordRectOffset) ||
        EntryText(menu).empty()) {
        return -1;
    }
    const auto row = static_cast<int>(GetFloat(target, kListIndex) +
                                      GetFloat(target, kColumn) * static_cast<float>(hints::kRowsPerColumn));
    const int glyph = CallThis<int>(kGetSelectedTileIndex, menu);
    if (row < 0 || row >= static_cast<int>(hints::kRows) || glyph < static_cast<int>(hints::kAddressPrefix)) {
        return -1;
    }
    const auto slot = static_cast<std::size_t>(row) * hints::kCharsPerRow + glyph - hints::kAddressPrefix;
    if (UsedBonuses(menu)[slot]) return -1;
    for (std::size_t index = 0; index < session.tokens.size(); ++index) {
        const auto& token = session.tokens[index];
        if (token.start != slot || session.tokensUsed[slot]) continue;
        if (token.kind == hints::TokenKind::Bug && session.burrow.under) continue;  // Underground: junk.
        // An asleep risky exploit is a plain bracket: the stock click handles it.
        if (hints::IsRisky(token.kind) && !RiskArmed(menu)) return -1;
        return static_cast<int>(index);
    }
    return -1;
}

void RewardExperience(int amount)
{
    const auto player = *reinterpret_cast<void* const*>(kPlayer);
    if (!player || amount <= 0) return;
    using Reward = void (__thiscall*)(void*, int);
    const auto reward = Read<Reward>(Read<const void*>(player, 0), kRewardExperienceSlot);
    if (InImage(reinterpret_cast<const void*>(reward))) reward(player, amount);
}

void GrantAttempts(Menu* menu, unsigned extra)
{
    const auto attempts = Read<unsigned>(menu, kAttemptsOffset);
    if (attempts == 1) {
        // Undo the blinking last-attempt warning, as the stock allowance reset does.
        const auto warning = Read<void*>(menu, kIoLinesOffset + sizeof(void*));
        if (warning) {
            CallThis<void>(kTextAssign, warning, SettingText(kHeader2Setting));
            CallThis<void>(kTextSetBlink, warning, false);
            CallThis<void>(kTextForceFinish, warning);
        }
    }
    Write(menu, kAttemptsOffset, attempts + extra);
    // A later stock reset refills to the total, so it must not take the extra away.
    if (Read<unsigned>(menu, kTotalAttemptsOffset) < attempts + extra) {
        Write(menu, kTotalAttemptsOffset, attempts + extra);
    }
    for (unsigned square = 0; square < extra; ++square) CallThis<void>(kAddAttemptSquare, menu);
}

// Takes attempts away the way a wrong guess does: one attempt square less each, and the
// blinking warning once a single attempt is left. Always leaves one.
void BurnAttempts(Menu* menu, unsigned burn)
{
    const auto attempts = Read<unsigned>(menu, kAttemptsOffset);
    if (attempts <= 1) return;
    if (burn > attempts - 1) burn = attempts - 1;
    Write(menu, kAttemptsOffset, attempts - burn);
    for (unsigned square = 0; square < burn; ++square) {
        const auto tile = CallThis<void*>(kListRemoveTail, At(menu, kGuessTilesOffset));
        if (!tile) break;
        // delete pSquare: the virtual (scalar deleting) destructor, slot 0.
        using Destroy = void* (__thiscall*)(void*, unsigned);
        Read<Destroy>(Read<const void*>(tile, 0), 0)(tile, 1);
    }
    if (attempts - burn == 1) {
        const auto warning = Read<void*>(menu, kIoLinesOffset + sizeof(void*));
        if (warning) {
            CallThis<void>(kTextAssign, warning, SettingText(kWarningSetting));
            CallThis<void>(kTextForceFinish, warning);
            CallThis<void>(kTextSetBlink, warning, true);
        }
    }
}

// Removes up to count duds while more than one word stays, logging the game's own line each time.
void RemoveDuds(Menu* menu, int count, LogLines& log)
{
    for (int dud = 0; dud < count && Read<unsigned>(menu, kWordsRemainingOffset) > 1; ++dud) {
        CallThis<void>(kRemoveDud, menu);
        log.Say(SettingText(kDudRemovedSetting));
    }
}

void SmileyEffect(Menu* menu, hints::TokenKind kind, LogLines& log)
{
    switch (kind) {
    case hints::TokenKind::Duds:
        RemoveDuds(menu, 2, log);
        break;
    case hints::TokenKind::Letters: {
        std::array<Tile*, hints::kRows> rows{};
        hints::Board board{};
        if (ReadBoard(menu, rows, board)) {
            const auto picked = hints::ChooseReveals(hints::CopyBoard(board), session.password,
                                                     session.rejected, session.reveals, 2, Random);
            session.reveals.insert(session.reveals.end(), picked.begin(), picked.end());
        }
        log.Say(config.lettersText);
        break;
    }
    case hints::TokenKind::Attempts: {
        const auto extra = 1 + static_cast<unsigned>(Random(2));
        GrantAttempts(menu, extra);
        log.Say(WithNumber(config.attemptsText, static_cast<int>(extra)));
        break;
    }
    case hints::TokenKind::Experience:
        // Nothing now: the reward comes only with the hack itself (see OnDoClick), so the face
        // cannot be farmed by walking out and back in.
        session.bonusXp += kSmileyXpBonus;
        log.Say(config.experienceText);
        break;
    default:
        break;
    }
}

// The text with its first %c replaced by letter.
std::string WithLetter(std::string text, char letter)
{
    const auto at = text.find("%c");
    if (at != std::string::npos) text.replace(at, 2, 1, letter);
    return text;
}

std::string HashLine(const hints::HashClue& clue)
{
    switch (clue.fact) {
    case hints::HashFact::Vowels: return WithNumber(config.hashVowelsText, clue.value);
    case hints::HashFact::FirstHalf: return clue.value ? config.hashFirstNzText : config.hashFirstAmText;
    case hints::HashFact::Dupes: return clue.value ? config.hashDupesYesText : config.hashDupesNoText;
    default: return clue.value ? config.hashColRightText : config.hashColLeftText;
    }
}

// One line of a sarcastic terminal's list, picked at random.
void SayQuip(LogLines& log, const std::vector<std::string>& lines)
{
    if (!lines.empty()) log.Say(lines[Random(lines.size())]);
}

// The sarcastic terminal's line for the last attempt, once per field.
void QuipLastTry(LogLines& log)
{
    if (session.anomaly != hints::Anomaly::Sarcastic || session.quippedLastTry) return;
    session.quippedLastTry = true;
    SayQuip(log, config.quipLastTryTexts);
}

// High Intelligence exploits. Without a readable password HASH and PEEK eat a dud instead.
// Returns whether the PEEK line must be remembered once the log is sent.
bool ExploitEffect(Menu* menu, hints::TokenKind kind, LogLines& log)
{
    switch (kind) {
    case hints::TokenKind::Hash: {
        std::array<Tile*, hints::kRows> rows{};
        hints::Board board{};
        if (session.password.empty() || !ReadBoard(menu, rows, board)) break;
        const auto formId = TerminalFormId(menu);
        const auto field = hints::CopyBoard(board);
        const auto clue = formId ? hints::ChooseHash(field, session.password, session.rejected, hints::TerminalRandom(formId, hints::kSaltHash))
                                 : hints::ChooseHash(field, session.password, session.rejected, Random);
        if (clue.fact == hints::HashFact::Count) break;
        log.Say(HashLine(clue));
        return false;
    }
    case hints::TokenKind::Peek: {
        if (session.password.empty()) break;
        const auto position = Random(session.password.size());
        // Echo, not Say: the whole line must stay on one log tile to be purged.
        log.Echo(WithLetter(WithNumber(config.peekText, static_cast<int>(position + 1)), session.password[position]));
        return true;
    }
    case hints::TokenKind::Overclock: {
        const auto burn = hints::OverclockBurn(Read<unsigned>(menu, kAttemptsOffset));
        BurnAttempts(menu, burn);
        session.riskXp += config.overclockXpBonus;
        log.Say(WithNumber(config.overclockText, static_cast<int>(burn)));
        log.Say(WithNumber(config.luckyXpText, static_cast<int>(std::lround(config.overclockXpBonus * 100))));
        if (Read<unsigned>(menu, kAttemptsOffset) == 1) QuipLastTry(log);
        return false;
    }
    case hints::TokenKind::ZeroDay:
        BurnAttempts(menu, Read<unsigned>(menu, kAttemptsOffset));
        session.riskXp += config.zeroDayXpBonus;
        log.Say(config.zeroDayText);
        log.Say(WithNumber(config.zeroDayXpText, static_cast<int>(std::lround(config.zeroDayXpBonus * 100))));
        QuipLastTry(log);
        return false;
    default:
        return false;
    }
    RemoveDuds(menu, 1, log);
    return false;
}

static void AnomalyEffect(Menu* menu, hints::TokenKind kind, LogLines& log)
{
    switch (kind) {
    case hints::TokenKind::Bug:
        log.Say(config.bugSquashedText);
        RemoveDuds(menu, 1, log);
        session.bonusXp += config.bugXpBonus;
        log.Say(WithNumber(config.luckyXpText, static_cast<int>(std::lround(config.bugXpBonus * 100))));
        break;
    case hints::TokenKind::Eyes:
        log.Say(config.eyesClickedText);
        RemoveDuds(menu, 1, log);
        break;
    default: {
        // The abduction: as the sweep runs down the screen, every line it passes loses its junk
        // (brackets and tokens with it) and the words picked here.
        log.Say(config.ufoClickedText);
        session.neon = true;
        session.cascadeStart = GetTickCount();
        session.abducting = true;
        session.linesTaken = 0;
        std::array<Tile*, hints::kRows> rows{};
        hints::Board board{};
        if (ReadBoard(menu, rows, board)) {
            session.stolen = hints::StolenWords(hints::CopyBoard(board), session.password,
                                                Read<unsigned>(menu, kWordLengthOffset), session.rejected, Random);
        }
        break;
    }
    }
}

// The slot machine pays what the terminal decided; the reels stop on the result.
void LuckyEffect(Menu* menu, std::size_t index, LogLines& log)
{
    const auto formId = TerminalFormId(menu);
    const auto outcome = formId ? hints::LuckyOutcomeForTerminal(config.luckyWeights, formId)
                                : static_cast<hints::LuckyOutcome>(hints::DrawWeighted(config.luckyWeights, Random));
    ShowFrame(menu, index, outcome == hints::LuckyOutcome::SnakeEyes ? hints::kSnakeEyesFrame
                                                                     : hints::FramesOf(hints::TokenKind::Lucky).rest,
              false);
    switch (outcome) {
    case hints::LuckyOutcome::JackpotXp:
        session.bonusXp += config.jackpotXpBonus;
        log.Say(config.luckyJackpotText);
        log.Say(WithNumber(config.luckyXpText, static_cast<int>(std::lround(config.jackpotXpBonus * 100))));
        break;
    case hints::LuckyOutcome::LuckyBreak:
        log.Say(config.luckyBreakText);
        GrantAttempts(menu, 1);
        log.Say(WithNumber(config.attemptsText, 1));
        RemoveDuds(menu, 1, log);
        break;
    case hints::LuckyOutcome::SmallWin:
        log.Say(config.luckySmallText);
        RemoveDuds(menu, 1, log);
        break;
    default:
        log.Say(config.snakeEyesText);
        break;
    }
}

static void AddUsedBonus(Menu* menu, std::size_t start)
{
    const unsigned slot = static_cast<unsigned>(start);
    CallThis<void>(kAddUsedBonus, At(menu, kUsedBonusesOffset), &slot);
}

void SpendArcadeToken(Menu* menu, Show show, LogLines& log)
{
    const auto index = ClaimArcadeToken(show, session.tokens, session.tokensUsed);
    if (index == session.tokens.size()) return;
    const auto& token = session.tokens[index];
    ShowFace(menu, index, false, false);
    AddUsedBonus(menu, token.start);
    log.Echo(hints::FramesOf(token.kind).rest);
}

// A token gives only its own effect, never the stock bracket bonus. The bookkeeping is the
// stock one: the bracket joins the used bonuses, the log scrolls, the entry clears.
bool HandleTokenClick(Menu* menu, int id, Tile* target)
{
    const int found = TokenAt(menu, target);
    if (found < 0) return false;
    const auto token = session.tokens[found];
    if (hints::IsArcadeToken(token.kind)) {
        // Preview only. Even a failed takeover leaves the bracket live.
        session.arcadeDue = ArcadeShow(token.kind);
        return true;
    }
    const auto index = static_cast<std::size_t>(found);
    session.faces[index].spin = 0;
    // The eyes shut and the bug lies squashed for good; the rest stop at rest.
    if (token.kind == hints::TokenKind::Eyes) ShowFrame(menu, index, hints::kEyesShut, false);
    else if (token.kind == hints::TokenKind::Bug) ShowFrame(menu, index, hints::kBugSquashed, false);
    else if (token.kind != hints::TokenKind::Lucky) ShowFace(menu, index, false, false);
    session.tokensUsed.set(token.start);

    auto kind = token.kind;
    if ((kind == hints::TokenKind::Letters || kind == hints::TokenKind::Jackpot) && session.password.empty()) {
        kind = hints::TokenKind::Duds;
    }
    const auto entry = At(menu, kEntryTextOffset);
    if (kind == hints::TokenKind::Jackpot) {
        // The face types the password for the player; the stock click then grants access
        // with its usual log, sound, experience and unlock.
        CallThis<void>(kTextAssign, entry, session.password.c_str());
        stockDoClick(menu, id, target);
        return true;
    }

    CallThis<bool>(kSoundPlay, At(menu, kEnterSoundOffset), false);
    CallThis<void>(kTextForceFinish, entry);
    AddUsedBonus(menu, token.start);

    LogLines log;
    log.Echo(token.kind == hints::TokenKind::Eyes ? hints::kEyesStare : hints::FramesOf(token.kind).rest);
    bool peek = false;
    if (kind == hints::TokenKind::Lucky) {
        LuckyEffect(menu, index, log);
    } else if (hints::IsAnomalyToken(kind)) {
        AnomalyEffect(menu, kind, log);
    } else if (hints::IsExploit(kind)) {
        peek = ExploitEffect(menu, kind, log);
    } else {
        SmileyEffect(menu, kind, log);
    }
    log.Send(menu);
    if (peek) {
        // The newest log tile carries the PEEK line; Update purges it later.
        const auto tail = Read<const LogNode*>(menu, kLogTailOffset);
        session.peekTile = tail ? tail->value : nullptr;
        session.peekLine = log.lines.back();
        session.peekDue = GetTickCount() + static_cast<DWORD>(config.peekDurationMs);
    }

    const auto header = Read<void*>(menu, kIoLinesOffset + 2 * sizeof(void*));
    if (header) {
        const auto text = std::to_string(Read<unsigned>(menu, kAttemptsOffset)) + " " +
                          SettingText(kHeader3Setting);
        CallThis<void>(kTextAssign, header, text.c_str());
        CallThis<void>(kTextForceFinish, header);
    }
    CallThis<void>(kClearEntry, menu);
    Write(menu, kSuppressEntryOffset, true);
    return true;
}

// Wild Wasteland's sarcastic terminal: a line after the first miss, at the last attempt and
// when the player gets in. Nothing else changes.
void Quip(Menu* menu, unsigned attemptsBefore, unsigned stageAfter)
{
    if (session.anomaly != hints::Anomaly::Sarcastic) return;
    LogLines log;
    if (stageAfter == kStageFinished) {
        SayQuip(log, config.quipWinTexts);
    } else if (stageAfter == kStageInGame) {
        const auto attempts = Read<unsigned>(menu, kAttemptsOffset);
        if (attempts < attemptsBefore && !session.quippedMiss) {
            session.quippedMiss = true;
            SayQuip(log, config.quipMissTexts);
        }
        if (attempts == 1 && attemptsBefore > 1) QuipLastTry(log);
    }
    log.Send(menu);
}

// Takes one word off the field the engine's own way (RemoveDud: dots on the tiles, the word out
// of wordList and iBufferPos, one word less). RemoveDud picks a random word below iWordsHave and
// skips the password; with the wanted word moved to the front and iWordsHave at 1 for the call
// it can only take that one. The positions are then shifted to match the list again. Never the
// password; false when the word is not in the list.
bool RemoveWordAt(Menu* menu, std::size_t start)
{
    struct WordNode {
        char* item;
        WordNode* next;
    };
    const auto have = Read<unsigned>(menu, kWordsRemainingOffset);
    const auto positions = Read<std::uint32_t*>(menu, kBufferPosOffset);
    const auto password = Read<const char*>(menu, kPasswordOffset);
    if (have < 2 || have > hints::kSlots || !positions || !password) return false;
    const auto head = reinterpret_cast<WordNode*>(static_cast<std::byte*>(static_cast<void*>(menu)) + kWordListOffset);
    WordNode* node = head;
    unsigned index = 0;
    for (; node && index < have && positions[index] != start; node = node->next) ++index;
    if (!node || index >= have || !node->item || std::strcmp(node->item, password) == 0) return false;
    std::swap(head->item, node->item);
    std::swap(positions[0], positions[index]);
    Write<unsigned>(menu, kWordsRemainingOffset, 1);
    CallThis<void>(kRemoveDud, menu);
    for (unsigned word = 0; word + 1 < have; ++word) positions[word] = positions[word + 1];
    positions[have - 1] = static_cast<std::uint32_t>(hints::kSlots);
    Write<unsigned>(menu, kWordsRemainingOffset, have - 1);
    return true;
}

// The UFO's haul, a line of the screen at a time as its sweep passes: the stolen words of the
// line go, then every glyph of its two rows that is not a letter turns to a dot, tokens included.
bool Abduct(Menu* menu)
{
    if (!session.abducting) return false;
    if (Read<unsigned>(menu, kStageOffset) != kStageInGame) {
        session.abducting = false;
        return false;
    }
    const auto elapsed = GetTickCount() - session.cascadeStart;
    bool changed = false;
    while (session.linesTaken < hints::kRowsPerColumn && hints::SweptPast(session.linesTaken, elapsed, kCascadeMs)) {
        const auto line = session.linesTaken++;
        const auto onLine = [line](std::size_t slot) { return slot / hints::kCharsPerRow % hints::kRowsPerColumn == line; };
        for (const auto start : session.stolen) {
            if (onLine(start)) RemoveWordAt(menu, start);
        }
        for (std::size_t index = session.tokens.size(); index--;) {
            if (!onLine(session.tokens[index].start)) continue;
            session.tokens.erase(session.tokens.begin() + static_cast<std::ptrdiff_t>(index));
            session.faces.erase(session.faces.begin() + static_cast<std::ptrdiff_t>(index));
        }
        std::array<Tile*, hints::kRows> rows{};
        hints::Board board{};
        if (!ReadBoard(menu, rows, board)) continue;
        auto field = hints::CopyBoard(board);
        for (const auto row : {line, line + hints::kRowsPerColumn}) {
            hints::DotJunk(field, row);
            WriteRow(rows[row], field, row);
        }
        changed = true;
    }
    if (session.linesTaken >= hints::kRowsPerColumn) session.abducting = false;
    if (changed) {
        RebuildTiles();
        RefreshEntry(menu);
    }
    return changed;
}

// PEEK's letter stays in the log only for a moment, then the line reads PURGED. The tile is
// looked up in the log again first: only a tile still there with our text is rewritten.
void PurgePeek(const Menu* menu)
{
    if (!session.peekTile || static_cast<LONG>(GetTickCount() - session.peekDue) < 0) return;
    const auto wanted = session.peekTile;
    session.peekTile = nullptr;
    auto node = Read<const LogNode*>(menu, kLogHeadOffset);
    for (std::size_t count = 0; node && count < 256; ++count, node = node->next) {
        if (node->value != wanted) continue;
        if (GetString(wanted) != session.peekLine) return;
        const auto line = ">" + config.peekPurgedText;
        CallThis<void>(kTileSetString, wanted, static_cast<unsigned>(kString), line.c_str(), true);
        reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
        return;
    }
}

} // namespace sth
