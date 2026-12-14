#pragma once

#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hints {

constexpr std::size_t kRowsPerColumn = 17;
constexpr std::size_t kColumns = 2;
constexpr std::size_t kRows = kRowsPerColumn * kColumns;
constexpr std::size_t kCharsPerRow = 12;
constexpr std::size_t kAddressPrefix = 7;
constexpr std::size_t kSlots = kRows * kCharsPerRow;

using Board = std::array<std::string_view, kRows>;
using Positions = std::bitset<kSlots>;

struct Rgb {
    int red;
    int green;
    int blue;
    constexpr bool operator==(const Rgb& other) const
    {
        return red == other.red && green == other.green && blue == other.blue;
    }
};

constexpr Rgb kAmber{255, 194, 86};
constexpr Rgb kCyan{105, 228, 255};
constexpr Rgb kLilac{254, 149, 242};
constexpr Rgb kGold{255, 215, 70};
constexpr Rgb kCoral{255, 110, 110};
constexpr Rgb kLime{170, 255, 80};
constexpr Rgb kRed{255, 40, 60};   // Far enough from the amber hint, unlike coral.

constexpr int ColorDistanceSquared(Rgb a, Rgb b)
{
    const int red = a.red - b.red;
    const int green = a.green - b.green;
    const int blue = a.blue - b.blue;
    return red * red + green * green + blue * blue;
}

constexpr Rgb HintColor(Rgb text)
{
    // Preserve the usual amber accent unless it is too close to the terminal ink.
    if (ColorDistanceSquared(text, kAmber) >= 150 * 150) return kAmber;
    return ColorDistanceSquared(text, kCyan) >= ColorDistanceSquared(text, kLilac)
        ? kCyan : kLilac;
}

// How many of the field's bracket pairs Science marks: a quarter of them at 25, half at 50,
// three quarters at 75 (rounded, at least one), all at 100, new ones included.
constexpr std::size_t HintCount(float science, std::size_t pairs)
{
    if (science >= 100) return kSlots;
    const std::size_t quarters = science >= 75 ? 3 : science >= 50 ? 2 : science >= 25 ? 1 : 0;
    if (!quarters || !pairs) return 0;
    const std::size_t count = (pairs * quarters * 2 + 4) / 8;  // pairs * quarters / 4, half up.
    return count ? count : 1;
}

constexpr bool IsLetter(char character)
{
    return (character >= 'A' && character <= 'Z') ||
           (character >= 'a' && character <= 'z');
}

constexpr char Upper(char character)
{
    return character >= 'a' && character <= 'z' ? static_cast<char>(character - 'a' + 'A') : character;
}

constexpr bool HasClosingBracket(std::string_view row, std::size_t opening)
{
    const auto pair = std::string_view("([{<").find(row[opening]);
    if (pair == std::string_view::npos) return false;

    const char closing = std::string_view(")]}>")[pair];
    for (auto index = opening + 1; index < row.size() && !IsLetter(row[index]); ++index) {
        if (row[index] == closing) return true;
    }
    return false;
}

inline Positions FindHints(const Board& board, const Positions& used, std::size_t limit)
{
    Positions result;
    for (std::size_t row = 0; row < kRowsPerColumn && limit; ++row) {
        for (std::size_t column = 0; column < kColumns && limit; ++column) {
            const auto line = column * kRowsPerColumn + row;
            for (std::size_t character = 0; character < board[line].size() && limit; ++character) {
                const auto position = line * kCharsPerRow + character;
                if (!used[position] && HasClosingBracket(board[line], character)) {
                    result.set(position);
                    --limit;
                }
            }
        }
    }
    return result;
}
using Snapshot = std::array<char, kSlots>;

inline Snapshot CopyBoard(const Board& board)
{
    Snapshot snapshot{};
    for (std::size_t row = 0; row < kRows; ++row) {
        board[row].copy(snapshot.data() + row * kCharsPerRow, kCharsPerRow);
    }
    return snapshot;
}

inline std::string_view LoggedGuess(std::string_view line, std::size_t wordLength)
{
    if (wordLength < 2 || wordLength > kCharsPerRow) return {};
    if (!line.empty() && line.front() == '>') line.remove_prefix(1);
    while (!line.empty() && line.front() == ' ') line.remove_prefix(1);
    if (line.size() < wordLength) return {};

    const auto word = line.substr(0, wordLength);
    for (const char character : word) {
        if (!IsLetter(character)) return {};
    }

    auto suffix = line.substr(wordLength);
    while (!suffix.empty() && suffix.front() == ' ') suffix.remove_prefix(1);
    if (suffix.empty()) return word;
    if (suffix.size() > 1 && (suffix.front() == '(' || suffix.front() == '[') &&
        suffix[1] >= '0' && suffix[1] <= '9' && suffix.find('/') != std::string_view::npos) {
        return word;
    }
    return {};
}

inline Positions WordPositions(const Snapshot& snapshot, std::string_view guess)
{
    Positions result;
    if (guess.empty() || guess.size() > snapshot.size()) return result;
    const std::string_view buffer(snapshot.data(), snapshot.size());
    auto start = buffer.find(guess);
    while (start != std::string_view::npos) {
        const auto end = start + guess.size();
        if ((start == 0 || !IsLetter(snapshot[start - 1])) &&
            (end == snapshot.size() || !IsLetter(snapshot[end]))) {
            for (auto index = start; index < end; ++index) result.set(index);
        }
        start = buffer.find(guess, end);
    }
    return result;
}

// Tokens: valid bonus brackets made only of the stock junk alphabet and digits, never letters,
// so the field looks the same and only our colour gives them away. The engine ends a bracket at
// a letter, never inside a token. Each kind has two frames it switches between; both keep the
// brackets, and their inner glyphs are never brackets. Smileys come at low Intelligence, the
// lucky slot machine at high Luck; one field may hold one of each.

// Exploits come after Lucky, Wild Wasteland's anomalies after the exploits: the smiley kinds
// index SmileyWeights, so their order stays.
enum class TokenKind : std::size_t {
    Duds, Letters, Attempts, Experience, Jackpot, Lucky, Hash, Peek, Overclock, ZeroDay, Bug, Eyes, Ufo, Pong, Decrypt, SectorZero, Lucky21, FeralHorde, Helios, Bankshot, Count
};
constexpr std::size_t kTokenKinds = static_cast<std::size_t>(TokenKind::Count);
constexpr std::size_t kSmileyKinds = 5;  // The first five kinds are smileys.

struct TokenFrames {
    std::string_view rest;
    std::string_view alt;  // A smiley's grimace; the slot machine's reels spin through digits.
};

constexpr std::array<TokenFrames, kTokenKinds> kTokenFrames{{
    {"{^=^}", "{^-^}"},  // Duds: chews.
    {"[@_@]", "[@.@]"},  // Letters: stares.
    {"(^_^)", "(-_-)"},  // Attempts: blinks.
    {"($_$)", "($.$)"},  // Experience (adds to the hacking reward): counts money.
    {"<*_*>", "<+_+>"},  // Jackpot: sparkles.
    {"[777]", "[357]"},  // Lucky: a slot machine.
    {"{#?#}", "{#=#}"},  // Hash: one fact about the password.
    {"<0?0>", "<0!0>"},  // Peek: one letter of the password, purged from the log soon after.
    {"[!+!]", "[!#!]"},  // Overclock: burns attempts for experience.
    {"[0*0]", "[0#0]"},  // Zero-day: one attempt left for more experience.
    {"<:8:>", "<;8;>"},  // Bug: a beetle with legs; they move with every step.
    {"(0_.)", "(._0)"},  // Eyes: look left or right (up and down below), toward the cursor.
    {"<=0=>", "<~0~>"},  // UFO: never switches; its lights blink by colour alone.
    {"{|*.|}", "{|.*|}"},  // Pong: a ball between two paddles, back and forth.
    {"[-+-]", "[=+=]"},    // Decryption under fire: the core between flickering beams.
    {"[-^-]", "[.^.]"},  // Sector Zero: a ship with pulsing wings.
    {"[:21]", "[.21]"},  // Lucky 21: pulsing card reader.
    {"<+*+>", "<*+*>"},  // Feral Horde: pulsing crosshair / muzzle flash.
    {"[=+]", "[-+]"},    // HELIOS CIRCUIT
    {"[/>]", "[->]"},    // Same closing angle in both frames. CanPlaceToken checks nearby '<'.
}};

constexpr const TokenFrames& FramesOf(TokenKind kind)
{
    return kTokenFrames[static_cast<std::size_t>(kind)];
}

// Glyphs a token takes on the field; both frames of a kind are as long.
constexpr std::size_t LengthOf(TokenKind kind)
{
    return FramesOf(kind).rest.size();
}

// The eyes look up and down too, stare while the cursor is on them, shut while it is off the field
// and shut for good once clicked; a squashed bug lies flat.
constexpr std::string_view kEyesUp = "('_')";
constexpr std::string_view kEyesDown = "(._.)";
constexpr std::string_view kEyesStare = "(*_*)";
constexpr std::string_view kEyesShut = "(-_-)";
constexpr std::string_view kBugSquashed = "<_*_>";
// Their moods over a word and their start at a click. No letters and no brackets inside, so a
// mood never changes which brackets pair.
constexpr std::string_view kEyesHappy = "(^.^)";
constexpr std::string_view kEyesDoubt = "(-_0)";       // A sideways squint, switching sides.
constexpr std::string_view kEyesDoubtOther = "(0_-)";
constexpr std::string_view kEyesSquint = "(=_=)";      // Screwed shut...
constexpr std::string_view kEyesPeek = "(=_.)";        // ...then one eye opens a crack.
constexpr std::string_view kEyesPeekLeft = "(._=)";
constexpr std::string_view kEyesWince = "(;_;)";       // A wrong guess.
constexpr std::string_view kEyesWow = "(0_0)";         // The allowance comes back.
constexpr std::array<std::string_view, 12> kEyesExtraFrames{
    kEyesUp, kEyesDown, kEyesStare, kEyesShut, kEyesHappy, kEyesDoubt, kEyesDoubtOther, kEyesSquint,
    kEyesPeek, kEyesPeekLeft, kEyesWince, kEyesWow};

constexpr bool IsSmiley(TokenKind kind)
{
    return static_cast<std::size_t>(kind) < kSmileyKinds;
}

// High Intelligence exploits; the risky two only work while attempts and words are left.
constexpr std::size_t kExploitKinds = 4;
constexpr TokenKind kFirstExploit = TokenKind::Hash;

constexpr bool IsExploit(TokenKind kind)
{
    return kind >= TokenKind::Hash && kind <= TokenKind::ZeroDay;
}

// Arcade games: each has its own token, so the player sees what it starts.
constexpr bool IsArcadeToken(TokenKind kind)
{
    return kind == TokenKind::Pong || kind == TokenKind::Decrypt ||
           kind == TokenKind::SectorZero || kind == TokenKind::Lucky21 ||
           kind == TokenKind::FeralHorde || kind == TokenKind::Helios || kind == TokenKind::Bankshot;
}

// Wild Wasteland's tokens: the crawling bug, the watching eyes and the UFO.
constexpr bool IsAnomalyToken(TokenKind kind)
{
    return kind == TokenKind::Bug || kind == TokenKind::Eyes || kind == TokenKind::Ufo;
}

constexpr bool IsRisky(TokenKind kind)
{
    return kind == TokenKind::Overclock || kind == TokenKind::ZeroDay;
}

// The slot machine's reels show digits; snake eyes stop at "[1.1]".
constexpr std::string_view kReelGlyphs = "0123456789.";
constexpr std::string_view kSnakeEyesFrame = "[1.1]";

// Whether text is a frame this kind can show: a reel position for the slot machine.
constexpr bool IsTokenFrame(TokenKind kind, std::string_view text)
{
    if (text.size() != LengthOf(kind)) return false;
    if (kind == TokenKind::Eyes) {
        for (const auto frame : kEyesExtraFrames) {
            if (text == frame) return true;
        }
    }
    if (kind != TokenKind::Lucky) return text == FramesOf(kind).rest || text == FramesOf(kind).alt;
    if (text.front() != '[' || text.back() != ']') return false;
    for (std::size_t index = 1; index + 1 < text.size(); ++index) {
        if (kReelGlyphs.find(text[index]) == std::string_view::npos) return false;
    }
    return true;
}

struct Token {
    std::size_t start;  // Slot of the opening bracket.
    TokenKind kind;
};

using SmileyWeights = std::array<int, kSmileyKinds>;
constexpr SmileyWeights kSmileyWeights{30, 30, 20, 17, 3};

inline std::string_view RowOf(const Snapshot& field, std::size_t row)
{
    return std::string_view(field.data() + row * kCharsPerRow, kCharsPerRow);
}

// A frame may go where the row has no letters and where every other bracket of the row keeps
// opening (or not opening) a bonus exactly as before.
inline bool CanPlaceToken(const Snapshot& field, std::size_t row, std::size_t column, std::string_view frame)
{
    const auto length = frame.size();
    if (column + length > kCharsPerRow) return false;
    const auto before = RowOf(field, row);
    std::array<char, kCharsPerRow> changed{};
    before.copy(changed.data(), kCharsPerRow);
    for (std::size_t index = 0; index < length; ++index) {
        if (IsLetter(before[column + index])) return false;
        changed[column + index] = frame[index];
    }
    const std::string_view after(changed.data(), changed.size());
    for (std::size_t index = 0; index < kCharsPerRow; ++index) {
        const bool inside = index >= column && index < column + length;
        const bool opens = HasClosingBracket(after, index);
        if (inside ? opens != (index == column) : opens != HasClosingBracket(before, index)) {
            return false;
        }
    }
    return true;
}

// Both frames must fit, since the token keeps switching between them on the field. Reel digits
// are neither letters nor brackets, so any reel position fits where these two do.
inline bool CanPlaceToken(const Snapshot& field, std::size_t row, std::size_t column, TokenKind kind)
{
    // The '>' in [/>] must not capture an earlier '<', even if that
    // opening already has a matching '>' farther along the row.
    if (kind == TokenKind::Bankshot) {
        const auto before = RowOf(field,row).substr(0,column);
        for (std::size_t i=before.size(); i>0; --i) {
            const char c = before[i-1];
            if (IsLetter(c) || c == '>') break;
            if (c == '<') return false;
        }
    }
    return CanPlaceToken(field, row, column, FramesOf(kind).rest) &&
           CanPlaceToken(field, row, column, FramesOf(kind).alt);
}

// An index drawn by weight; random(n) returns a value in [0, n). weights.size() when all are 0.
template <class Weights, class Random>
std::size_t DrawWeighted(const Weights& weights, Random&& random)
{
    std::size_t total = 0;
    for (const int weight : weights) total += weight > 0 ? static_cast<std::size_t>(weight) : 0;
    if (!total) return weights.size();
    auto roll = random(total);
    for (std::size_t index = 0; index < weights.size(); ++index) {
        const auto weight = weights[index] > 0 ? static_cast<std::size_t>(weights[index]) : 0;
        if (roll < weight) return index;
        roll -= weight;
    }
    return weights.size();
}

// A smiley kind drawn by weight. Count when all weights are 0.
template <class Random>
TokenKind DrawSmileyKind(const SmileyWeights& weights, Random&& random)
{
    const auto index = DrawWeighted(weights, random);
    return index < kSmileyKinds ? static_cast<TokenKind>(index) : TokenKind::Count;
}

// Every choice a terminal makes comes from its reference's form ID, each with its own salt, so
// walking out and back in changes only where the tokens sit.
// New choices take a new salt; the old ones never change.
enum Salt : std::uint64_t {
    kSaltSmiley = 0, kSaltLucky = 1, kSaltLuckyOutcome = 2, kSaltAnomaly = 3, kSaltAnomalyKind = 4,
    kSaltExploit = 5, kSaltHash = 6, kSaltBrackets = 7, kSaltEyesHonest = 8, kSaltEyesMood = 9,
    kSaltArcadeGame = 10, kSaltArcadeChance = 11, kSaltHordeWeapon = 12
};

inline std::uint64_t TerminalHash(std::uint32_t formId, std::uint64_t salt)
{
    std::uint64_t state = formId * 0x9E3779B97F4A7C15ull + 0x5F3759DFull + salt * 0xD1B54A32D192ED03ull;
    state = (state ^ (state >> 30)) * 0xBF58476D1CE4E5B9ull;
    state = (state ^ (state >> 27)) * 0x94D049BB133111EBull;
    return state ^ (state >> 31);
}

inline auto TerminalRandom(std::uint32_t formId, std::uint64_t salt)
{
    return [state = TerminalHash(formId, salt)](std::size_t count) { return static_cast<std::size_t>(state % count); };
}

// The smiley kind a terminal always shows (as long as the weights stay the same).
inline TokenKind KindForTerminal(const SmileyWeights& weights, std::uint32_t formId)
{
    return DrawSmileyKind(weights, TerminalRandom(formId, kSaltSmiley));
}

// The slot machine: whether a terminal has one depends on Luck, what it pays on the terminal.
enum class LuckyOutcome : std::size_t { JackpotXp, LuckyBreak, SmallWin, SnakeEyes, Count };
constexpr std::size_t kLuckyOutcomes = static_cast<std::size_t>(LuckyOutcome::Count);
using LuckyWeights = std::array<int, kLuckyOutcomes>;
constexpr LuckyWeights kLuckyWeights{20, 35, 25, 20};
using LuckyChances = std::array<int, 3>;  // Percent of terminals at Luck 8, 9 and 10.
constexpr LuckyChances kLuckyChances{35, 55, 75};

constexpr int LuckyChance(const LuckyChances& chances, float luck)
{
    return luck >= 10 ? chances[2] : luck >= 9 ? chances[1] : luck >= 8 ? chances[0] : 0;
}

inline bool LuckyForTerminal(int chancePercent, std::uint32_t formId)
{
    return chancePercent > 0 && static_cast<int>(TerminalHash(formId, kSaltLucky) % 100) < chancePercent;
}

inline LuckyOutcome LuckyOutcomeForTerminal(const LuckyWeights& weights, std::uint32_t formId)
{
    return static_cast<LuckyOutcome>(DrawWeighted(weights, TerminalRandom(formId, kSaltLuckyOutcome)));
}

// Stock brackets: the stock junk throws 8 to 15+ pairs on a field. A cap per lock level (Very
// Easy to Very Hard) keeps a few; each level gives a range, and each terminal picks its number
// in it once.
struct CapRange {
    int low;
    int high;
};
constexpr std::size_t kLockLevels = 5;
using BracketCaps = std::array<CapRange, kLockLevels>;
constexpr BracketCaps kBracketCaps{{{4, 4}, {4, 4}, {3, 4}, {3, 3}, {2, 3}}};

// "4,4,3-4,3,2-3": one entry per lock level, a number or a range. Entries that do not read keep
// the fallback; a range written high to low is turned round.
inline BracketCaps ParseBracketCaps(std::string_view text, BracketCaps caps)
{
    const auto number = [&](int& value) {
        while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
        if (text.empty() || text.front() < '0' || text.front() > '9') return false;
        value = 0;
        while (!text.empty() && text.front() >= '0' && text.front() <= '9') {
            value = (std::min)(value * 10 + (text.front() - '0'), 99);
            text.remove_prefix(1);
        }
        while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
        return true;
    };
    for (auto& cap : caps) {
        int low = 0;
        if (!number(low)) break;
        int high = low;
        if (!text.empty() && text.front() == '-') {
            text.remove_prefix(1);
            if (!number(high)) break;
        }
        cap = {(std::min)(low, high), (std::max)(low, high)};
        if (text.empty() || text.front() != ',') break;
        text.remove_prefix(1);
    }
    return caps;
}

template <class Random>
std::size_t DrawCap(const BracketCaps& caps, int lockLevel, Random&& random)
{
    const auto& cap = caps[static_cast<std::size_t>(std::clamp(lockLevel, 0, static_cast<int>(kLockLevels) - 1))];
    return static_cast<std::size_t>(cap.low + static_cast<int>(random(static_cast<std::size_t>(cap.high - cap.low + 1))));
}

inline std::size_t CapForTerminal(const BracketCaps& caps, int lockLevel, std::uint32_t formId)
{
    return DrawCap(caps, lockLevel, TerminalRandom(formId, kSaltBrackets));
}

// The slots of every opening bracket that has a pair. One closing bracket may serve several.
inline std::vector<std::size_t> StockOpenings(const Snapshot& field)
{
    std::vector<std::size_t> openings;
    for (std::size_t row = 0; row < kRows; ++row) {
        const std::string_view line(field.data() + row * kCharsPerRow, kCharsPerRow);
        for (std::size_t column = 0; column < kCharsPerRow; ++column) {
            if (HasClosingBracket(line, column)) openings.push_back(row * kCharsPerRow + column);
        }
    }
    return openings;
}

// The stock junk without its brackets.
constexpr std::string_view kQuietJunk = "!@#$%^*_+=-`|;':,./?\\\"";

// Leaves at most keep pairs: the opening brackets of the others, picked at random, turn into
// junk without brackets. Taking an opening bracket away never makes or breaks another pair,
// while taking a closing one could hand its opening bracket to the next one along. Returns how
// many went.
template <class Random>
std::size_t ThinBrackets(Snapshot& field, std::size_t keep, Random&& random)
{
    auto openings = StockOpenings(field);
    std::size_t removed = 0;
    while (openings.size() > keep) {
        const auto pick = random(openings.size());
        field[openings[pick]] = kQuietJunk[random(kQuietJunk.size())];
        openings.erase(openings.begin() + static_cast<std::ptrdiff_t>(pick));
        ++removed;
    }
    return removed;
}

// Wild Wasteland: a quarter of terminals carry one anomaly, each kind as often as its weight says.
enum class Anomaly : std::size_t { None, Bug, Eyes, Ufo, Ghost, Sarcastic, Matrix };
constexpr std::size_t kAnomalyKinds = 6;
using AnomalyWeights = std::array<int, kAnomalyKinds>;  // Bug to Matrix, in enum order.
constexpr AnomalyWeights kAnomalyWeights{1, 1, 1, 1, 1, 1};

// Arcade games: rolled independently of Wild Wasteland; each terminal always offers the same one.
enum class ArcadeGame : std::size_t { Pong, Decrypt, SectorZero, Lucky21, FeralHorde, Helios, Bankshot };
constexpr std::size_t kArcadeGames = 7;
using ArcadeWeights = std::array<int, kArcadeGames>;
constexpr ArcadeWeights kArcadeWeights{1, 1, 1, 1, 1, 1, 1};

constexpr TokenKind ArcadeToken(ArcadeGame game)
{
    if (game == ArcadeGame::Helios) return TokenKind::Helios;
    if (game == ArcadeGame::Bankshot) return TokenKind::Bankshot;
    if (game == ArcadeGame::FeralHorde) return TokenKind::FeralHorde;
    if (game == ArcadeGame::Lucky21) return TokenKind::Lucky21;
    if (game == ArcadeGame::SectorZero) return TokenKind::SectorZero;
    return game == ArcadeGame::Decrypt ? TokenKind::Decrypt : TokenKind::Pong;
}

// The token an anomaly plants on the field, Count for the ones that plant none.
constexpr TokenKind AnomalyToken(Anomaly anomaly)
{
    return anomaly == Anomaly::Bug ? TokenKind::Bug
         : anomaly == Anomaly::Eyes ? TokenKind::Eyes
         : anomaly == Anomaly::Ufo ? TokenKind::Ufo : TokenKind::Count;
}

inline Anomaly AnomalyForTerminal(int chancePercent, const AnomalyWeights& weights, std::uint32_t formId)
{
    if (chancePercent <= 0 || static_cast<int>(TerminalHash(formId, kSaltAnomaly) % 100) >= chancePercent) {
        return Anomaly::None;
    }
    const auto index = DrawWeighted(weights, TerminalRandom(formId, kSaltAnomalyKind));
    return index < kAnomalyKinds ? static_cast<Anomaly>(1 + index) : Anomaly::None;
}

inline bool ArcadeForTerminal(int chancePercent, std::uint32_t formId)
{
    return chancePercent > 0 && static_cast<int>(TerminalHash(formId, kSaltArcadeChance) % 100) < chancePercent;
}

// Which arcade game a terminal has; Pong when all weights are 0.
inline ArcadeGame ArcadeGameForTerminal(const ArcadeWeights& weights, std::uint32_t formId)
{
    const auto index = DrawWeighted(weights, TerminalRandom(formId, kSaltArcadeGame));
    return index < kArcadeGames ? static_cast<ArcadeGame>(index) : ArcadeGame::Pong;
}

inline bool AnyArcadeWeight(const ArcadeWeights& weights)
{
    for (int w : weights) if (w > 0) return true;
    return false;
}

// Exploits by Intelligence (counting effects): the weights of tier INT 8, 9 or 10+ (HASH, PEEK,
// OVERCLOCK, ZERO-DAY), and each kind only from its own minimum.
using ExploitWeights = std::array<int, kExploitKinds>;
using ExploitTiers = std::array<ExploitWeights, 3>;
constexpr ExploitTiers kExploitTiers{{{55, 45, 0, 0}, {35, 35, 30, 0}, {25, 25, 25, 25}}};
struct ExploitMinimums {
    int hashPeek = 8;
    int overclock = 9;
    int zeroDay = 10;
};

inline ExploitWeights ExploitWeightsFor(float intelligence, const ExploitTiers& tiers, ExploitMinimums minimums)
{
    auto weights = tiers[intelligence >= 10 ? 2 : intelligence >= 9 ? 1 : 0];
    const int needed[kExploitKinds] = {minimums.hashPeek, minimums.hashPeek, minimums.overclock, minimums.zeroDay};
    for (std::size_t kind = 0; kind < kExploitKinds; ++kind) {
        if (intelligence < static_cast<float>(needed[kind])) weights[kind] = 0;
    }
    return weights;
}

template <class Random>
TokenKind DrawExploit(const ExploitWeights& weights, Random&& random)
{
    const auto index = DrawWeighted(weights, random);
    return index < kExploitKinds ? static_cast<TokenKind>(static_cast<std::size_t>(kFirstExploit) + index)
                                 : TokenKind::Count;
}

inline TokenKind ExploitForTerminal(const ExploitWeights& weights, std::uint32_t formId)
{
    return DrawExploit(weights, TerminalRandom(formId, kSaltExploit));
}

// The extra experience paid on top of the stock hacking reward: every bonus adds up, the sum
// stops at the cap.
inline int BonusXp(int base, float bonus, float cap)
{
    const float multiplier = bonus < cap ? bonus : cap;
    if (base <= 0 || multiplier <= 0) return 0;
    return static_cast<int>(std::lround(static_cast<float>(base) * multiplier));
}

// Splits a log message into terminal lines of at most width characters after the ">", at
// spaces where it can. The stock log does the same with its own two-line messages.
inline std::vector<std::string> WrapLog(std::string_view text, std::size_t width)
{
    if (width < 1) width = 1;
    std::vector<std::string> lines;
    std::string line;
    while (!text.empty()) {
        while (!text.empty() && text.front() == ' ') text.remove_prefix(1);
        if (text.empty()) break;
        auto end = text.find(' ');
        if (end == std::string_view::npos) end = text.size();
        auto word = text.substr(0, end);
        text.remove_prefix(end);
        while (!word.empty()) {
            const auto room = line.empty() ? width : (line.size() + 1 < width ? width - line.size() - 1 : 0);
            if (word.size() <= room) {
                if (!line.empty()) line += ' ';
                line += word;
                word = {};
            } else if (!line.empty()) {
                lines.push_back(">" + line);
                line.clear();
            } else {
                lines.push_back(">" + std::string(word.substr(0, width)));
                word.remove_prefix(width);
            }
        }
    }
    if (!line.empty()) lines.push_back(">" + line);
    return lines;
}

constexpr bool IsBracket(char character)
{
    return std::string_view("()[]{}<>").find(character) != std::string_view::npos;
}

// Whether glyphs from column to column + length of a row stay at least one glyph away from the
// glyphs in apart.
inline bool KeepsApart(const Positions& apart, std::size_t row, std::size_t column, std::size_t length)
{
    const auto first = column ? column - 1 : column;
    const auto last = column + length < kCharsPerRow ? column + length : column + length - 1;
    for (auto index = first; index <= last; ++index) {
        if (apart[row * kCharsPerRow + index]) return false;
    }
    return true;
}

// Whether glyphs from slot on hold no bracket: a crawling bug only ever covers such junk, so
// stepping off never uncovers a bonus nobody saw.
inline bool BracketFree(const Snapshot& field, std::size_t slot, std::size_t length)
{
    for (std::size_t index = 0; index < length; ++index) {
        if (IsBracket(field[slot + index])) return false;
    }
    return true;
}

// Writes one token of the given kind into the field at a random fitting spot, at least one glyph
// away from the tokens already planted (taken holds their glyphs and gets this one's).
template <class Random>
std::vector<Token> PlantToken(Snapshot& field, TokenKind kind, Positions& taken, Random&& random)
{
    if (kind == TokenKind::Count) return {};
    const auto length = LengthOf(kind);
    std::vector<std::size_t> spots;
    for (std::size_t row = 0; row < kRows; ++row) {
        for (std::size_t column = 0; column + length <= kCharsPerRow; ++column) {
            const auto slot = row * kCharsPerRow + column;
            if (KeepsApart(taken, row, column, length) && CanPlaceToken(field, row, column, kind) &&
                (kind != TokenKind::Bug || BracketFree(field, slot, length))) {
                spots.push_back(slot);
            }
        }
    }
    if (spots.empty()) return {};
    const auto start = spots[random(spots.size())];
    FramesOf(kind).rest.copy(field.data() + start, length);
    for (std::size_t index = 0; index < length; ++index) taken.set(start + index);
    return {{start, kind}};
}

// The field without a token: the glyphs that lay under it back in place.
inline Snapshot Uncover(Snapshot field, std::size_t start, std::string_view under)
{
    under.copy(field.data() + start, under.size());
    return field;
}

// Where the crawling bug may step next: one or two glyphs along its row, or straight up or down
// within its column of the field. bare is the field without the bug. A step covers only junk
// without brackets, keeps every bracket of its row as it was, stays a glyph away from the glyphs
// in apart (other tokens) and covers none in avoid (used brackets, the glyph under the cursor).
inline std::vector<std::size_t> CrawlSpots(const Snapshot& bare, std::size_t start, TokenKind kind,
                                           const Positions& apart, const Positions& avoid)
{
    const auto length = LengthOf(kind);
    const auto row = start / kCharsPerRow;
    const auto column = start % kCharsPerRow;
    std::vector<std::size_t> spots;
    const auto consider = [&](std::size_t toRow, std::size_t toColumn) {
        if (toColumn + length > kCharsPerRow) return;
        const auto slot = toRow * kCharsPerRow + toColumn;
        if (slot == start || !BracketFree(bare, slot, length)) return;
        for (std::size_t index = 0; index < length; ++index) {
            if (avoid[slot + index]) return;
        }
        if (KeepsApart(apart, toRow, toColumn, length) && CanPlaceToken(bare, toRow, toColumn, kind)) {
            spots.push_back(slot);
        }
    };
    for (const int step : {-2, -1, 1, 2}) {
        const int to = static_cast<int>(column) + step;
        if (to >= 0) consider(row, static_cast<std::size_t>(to));
    }
    if (row % kRowsPerColumn > 0) consider(row - 1, column);
    if (row % kRowsPerColumn + 1 < kRowsPerColumn) consider(row + 1, column);
    return spots;
}

// Moves a token to another start: what lay under it goes back, under takes the glyphs the new
// spot covered and the frame goes there.
inline void MoveToken(Snapshot& field, Token& token, std::string& under, std::size_t to, std::string_view frame)
{
    under.copy(field.data() + token.start, under.size());
    under.assign(field.data() + to, frame.size());
    frame.copy(field.data() + to, frame.size());
    token.start = to;
}

// Where the cursor is: a row of the field and a glyph of it, counting the address.
struct Cursor {
    bool over = false;  // False when the cursor is not over the field.
    std::size_t row = 0;
    std::size_t glyph = 0;
};

// Where the watching eyes look: the quarter around them the cursor is in, split by
// the diagonals. dx is the cursor's offset to the right, dy upward. To keep the eyes from
// twitching on a diagonal, the other axis must win by a fifth before they turn.
enum class Gaze { Left, Right, Up, Down };

constexpr Gaze GazeToward(float dx, float dy, Gaze current)
{
    const float across = dx < 0 ? -dx : dx;
    const float along = dy < 0 ? -dy : dy;
    const bool wasSideways = current == Gaze::Left || current == Gaze::Right;
    const bool sideways = wasSideways ? across * 1.2f >= along : across > along * 1.2f;
    if (sideways) return dx < 0 ? Gaze::Left : dx > 0 ? Gaze::Right : current;
    return dy > 0 ? Gaze::Up : dy < 0 ? Gaze::Down : current;
}

constexpr std::string_view GazeFrame(Gaze gaze)
{
    return gaze == Gaze::Left ? FramesOf(TokenKind::Eyes).rest
         : gaze == Gaze::Right ? FramesOf(TokenKind::Eyes).alt
         : gaze == Gaze::Up ? kEyesUp : kEyesDown;
}

// The watching eyes' mood over a word. Each word of a terminal has one, drawn once by what the
// word is: the password, a close word (at least half its letters in place) or another. A mood
// may lie: first an honest roll (bigger at high Luck) gives the true one, else the class's
// weights decide. Being fixed per word, hovering again never rolls anew.
enum class EyesMood : std::size_t { Happy, Doubt, Squint, None };
enum class WordClass : std::size_t { Password, Close, Other };
constexpr std::size_t kEyesMoods = 3;
using MoodWeights = std::array<int, kEyesMoods>;
struct EyesTables {
    std::array<MoodWeights, 3> byClass{{{60, 30, 10}, {35, 40, 25}, {20, 40, 40}}};
    std::array<int, 3> honestByLuck{10, 20, 30};  // Percent told true outright at Luck 8, 9 and 10.
};

inline std::size_t Likeness(std::string_view a, std::string_view b)
{
    std::size_t same = 0;
    for (std::size_t index = 0; index < a.size() && index < b.size(); ++index) same += Upper(a[index]) == Upper(b[index]);
    return same;
}

inline WordClass ClassOf(std::string_view word, std::string_view password)
{
    if (Likeness(word, password) == password.size() && word.size() == password.size()) return WordClass::Password;
    return Likeness(word, password) * 2 >= password.size() ? WordClass::Close : WordClass::Other;
}

constexpr EyesMood TrueMood(WordClass kind)
{
    return kind == WordClass::Password ? EyesMood::Happy : kind == WordClass::Close ? EyesMood::Doubt : EyesMood::Squint;
}

constexpr int HonestChance(const EyesTables& tables, float luck)
{
    return luck >= 10 ? tables.honestByLuck[2] : luck >= 9 ? tables.honestByLuck[1] : luck >= 8 ? tables.honestByLuck[0] : 0;
}

template <class HonestRandom, class MoodRandom>
EyesMood DrawMood(WordClass kind, const EyesTables& tables, int honest, HonestRandom&& honestRandom,
                  MoodRandom&& moodRandom)
{
    if (honest > 0 && static_cast<int>(honestRandom(100)) < honest) return TrueMood(kind);
    const auto index = DrawWeighted(tables.byClass[static_cast<std::size_t>(kind)], moodRandom);
    return index < kEyesMoods ? static_cast<EyesMood>(index) : EyesMood::None;
}

inline std::uint32_t WordHash(std::string_view word)
{
    std::uint32_t hash = 2166136261u;
    for (const char character : word) hash = (hash ^ static_cast<unsigned char>(Upper(character))) * 16777619u;
    return hash;
}

// The mood a terminal's eyes always show over this word (the field is new on each visit, the
// words keep their moods).
inline EyesMood MoodForTerminal(std::string_view word, std::string_view password, const EyesTables& tables,
                                int honest, std::uint32_t formId)
{
    const auto key = formId ^ WordHash(word);
    return DrawMood(ClassOf(word, password), tables, honest, TerminalRandom(key, kSaltEyesHonest),
                    TerminalRandom(key, kSaltEyesMood));
}

// The eyes think a moment before a mood shows, so sweeping the cursor along does not flicker.
constexpr unsigned kEyesThinkMs = 250;

// The eyes hold a look for a moment before taking a new one, so a cursor wandering along a line
// between two quarters (or over junk between words) does not make them flicker. Reactions,
// moods and nervous darting come at once: they carry their own timing.
constexpr unsigned kEyesSettleMs = 180;

struct FrameSettle {
    std::string_view shown;
    std::string_view pending;
    unsigned since = 0;
};

// Leaving a mood waits longer than a new word takes to show its own (kEyesThinkMs), so moving
// from word to word goes straight from one mood to the next.
constexpr unsigned kEyesMoodHoldMs = 320;

constexpr bool IsMoodFrame(std::string_view frame)
{
    return frame == kEyesHappy || frame == kEyesDoubt || frame == kEyesDoubtOther || frame == kEyesSquint ||
           frame == kEyesPeek || frame == kEyesPeekLeft;
}

inline std::string_view Settle(FrameSettle& settle, std::string_view wanted, unsigned now, bool instant,
                               unsigned delay = kEyesSettleMs)
{
    if (instant || settle.shown.empty() || wanted == settle.shown) {
        settle.shown = wanted;
        settle.pending = {};
        return wanted;
    }
    if (wanted != settle.pending) {
        settle.pending = wanted;
        settle.since = now;
    }
    if (now - settle.since >= delay) {
        settle.shown = wanted;
        settle.pending = {};
    }
    return settle.shown;
}

// A mood's frame, elapsed milliseconds after it showed. Doubt squints one side then the other;
// a squint screws the eyes shut, then one opens a crack (on the side the eyes looked) and shuts
// again, over and over.
constexpr std::string_view MoodFrame(EyesMood mood, unsigned elapsed, bool lookLeft)
{
    switch (mood) {
    case EyesMood::Happy:
        return kEyesHappy;
    case EyesMood::Doubt:
        return (elapsed / 900) % 2 ? kEyesDoubtOther : kEyesDoubt;
    case EyesMood::Squint:
        if (elapsed < 700 || (elapsed - 700) % 1800 >= 1000) return kEyesSquint;
        return lookLeft ? kEyesPeekLeft : kEyesPeek;
    default:
        return {};
    }
}

// On the last attempt the eyes dart left and right in short bursts; empty between them.
constexpr std::string_view NervousFrame(unsigned milliseconds)
{
    const auto phase = milliseconds % 1800;
    if (phase >= 660) return {};
    return (phase / 220) % 2 ? FramesOf(TokenKind::Eyes).alt : FramesOf(TokenKind::Eyes).rest;
}

// A slot on the screen, in glyphs: x across both columns of the field (a column is its address,
// its twelve glyphs and a gap), y down the rows. Distances count a glyph as 0.6 of a row, as wide
// as it looks.
struct GridPoint {
    float x;
    float y;
};

constexpr float kColumnStride = static_cast<float>(kAddressPrefix + kCharsPerRow + 2);

constexpr GridPoint SlotPoint(std::size_t slot, float length = 1.0f)
{
    const auto row = slot / kCharsPerRow;
    return {static_cast<float>(row / kRowsPerColumn) * kColumnStride + static_cast<float>(kAddressPrefix + slot % kCharsPerRow) +
                (length - 1.0f) / 2.0f,
            static_cast<float>(row % kRowsPerColumn)};
}

constexpr GridPoint CursorPoint(Cursor cursor)
{
    return {static_cast<float>(cursor.row / kRowsPerColumn) * kColumnStride + static_cast<float>(cursor.glyph),
            static_cast<float>(cursor.row % kRowsPerColumn)};
}

inline float GridDistance(GridPoint a, GridPoint b)
{
    const float x = (a.x - b.x) * 0.6f;
    const float y = a.y - b.y;
    return std::sqrt(x * x + y * y);
}

// Where the bug may come up after burrowing: anywhere it could be planted (junk without brackets,
// keeping its row's brackets, a glyph away from apart) and covering nothing in avoid.
inline std::vector<std::size_t> EmergeSpots(const Snapshot& bare, TokenKind kind, const Positions& apart,
                                            const Positions& avoid)
{
    const auto length = LengthOf(kind);
    std::vector<std::size_t> spots;
    for (std::size_t row = 0; row < kRows; ++row) {
        for (std::size_t column = 0; column + length <= kCharsPerRow; ++column) {
            const auto slot = row * kCharsPerRow + column;
            bool free = BracketFree(bare, slot, length);
            for (std::size_t index = 0; index < length && free; ++index) free = !avoid[slot + index];
            if (free && KeepsApart(apart, row, column, length) && CanPlaceToken(bare, row, column, kind)) {
                spots.push_back(slot);
            }
        }
    }
    return spots;
}

// The spot the bug digs to. Calm, it comes up nearby (3 to 9 rows' worth away). In a panic it
// flees: among the spots at least 8 away from the cursor, else the farthest quarter of them.
template <class Random>
std::size_t ChooseBurrow(const std::vector<std::size_t>& spots, std::size_t from, TokenKind kind, bool panic,
                         GridPoint cursor, Random&& random)
{
    const float length = static_cast<float>(LengthOf(kind));
    const auto here = SlotPoint(from, length);
    std::vector<std::size_t> picks;
    if (panic) {
        std::vector<std::pair<float, std::size_t>> ranked;
        for (const auto spot : spots) ranked.push_back({GridDistance(SlotPoint(spot, length), cursor), spot});
        for (const auto& [distance, spot] : ranked) {
            if (distance >= 8.0f) picks.push_back(spot);
        }
        if (picks.empty()) {
            std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            for (std::size_t index = 0; index < ranked.size() && index < (ranked.size() + 3) / 4; ++index) {
                picks.push_back(ranked[index].second);
            }
        }
    } else {
        for (const auto spot : spots) {
            const float distance = GridDistance(SlotPoint(spot, length), here);
            if (distance >= 3.0f && distance <= 9.0f) picks.push_back(spot);
        }
        if (picks.empty()) {
            for (const auto spot : spots) {
                if (spot != from) picks.push_back(spot);
            }
        }
    }
    return picks.empty() ? from : picks[random(picks.size())];
}

// A panicking bug's step: the crawl spot farthest from the cursor; from (stay) when none is
// farther than where it is.
inline std::size_t FleeStep(const std::vector<std::size_t>& spots, std::size_t from, TokenKind kind, GridPoint cursor)
{
    const float length = static_cast<float>(LengthOf(kind));
    float best = GridDistance(SlotPoint(from, length), cursor);
    std::size_t pick = from;
    for (const auto spot : spots) {
        const float distance = GridDistance(SlotPoint(spot, length), cursor);
        if (distance > best) {
            best = distance;
            pick = spot;
        }
    }
    return pick;
}

// The slot of the field a point of the bug's way underground lies on, kSlots off the field (the
// gap between the columns).
inline std::size_t SlotAt(GridPoint point)
{
    const int columnOfField = point.x >= kColumnStride ? 1 : 0;
    const int glyph = static_cast<int>(std::lround(point.x - static_cast<float>(columnOfField) * kColumnStride)) -
                      static_cast<int>(kAddressPrefix);
    const int line = static_cast<int>(std::lround(point.y));
    if (glyph < 0 || glyph >= static_cast<int>(kCharsPerRow) || line < 0 || line >= static_cast<int>(kRowsPerColumn)) {
        return kSlots;
    }
    return (static_cast<std::size_t>(columnOfField) * kRowsPerColumn + static_cast<std::size_t>(line)) * kCharsPerRow +
           static_cast<std::size_t>(glyph);
}

template <class Random>
std::vector<Token> PlantToken(Snapshot& field, TokenKind kind, Random&& random)
{
    Positions taken;
    return PlantToken(field, kind, taken, random);
}

inline Positions TokenOpenings(const std::vector<Token>& tokens)
{
    Positions result;
    for (const auto& token : tokens) result.set(token.start);
    return result;
}

// Start slots of the words still on the field: runs of exactly wordLength letters. Words
// wrap from one row into the next, as the engine lays them out in one buffer.
inline std::vector<std::size_t> WordStarts(const Snapshot& field, std::size_t wordLength)
{
    std::vector<std::size_t> starts;
    std::size_t index = 0;
    while (index < field.size()) {
        if (!IsLetter(field[index])) {
            ++index;
            continue;
        }
        auto end = index;
        while (end < field.size() && IsLetter(field[end])) ++end;
        if (end - index == wordLength) starts.push_back(index);
        index = end;
    }
    return starts;
}

// Words still in play: on the field and not rejected (a removed dud is dots already).
inline std::size_t LiveWords(const Snapshot& field, std::size_t wordLength, const Positions& rejected)
{
    std::size_t count = 0;
    for (const auto start : WordStarts(field, wordLength)) count += !rejected[start];
    return count;
}

// OVERCLOCK and ZERO-DAY take attempts, so they only work while there are two or more attempts
// and enough live words; otherwise they are plain brackets.
constexpr bool RiskArmed(unsigned attempts, std::size_t liveWords, std::size_t minLiveWords)
{
    return attempts >= 2 && liveWords >= minLiveWords;
}

// OVERCLOCK burns two attempts, but always leaves one.
constexpr unsigned OverclockBurn(unsigned attempts)
{
    return attempts <= 1 ? 0 : attempts - 1 < 2 ? attempts - 1 : 2;
}

// HASH tells one fact about the password. Each fact has a value per word; a fact is worth
// telling when some live word's value differs from the password's.
enum class HashFact : std::size_t { Vowels, FirstHalf, Dupes, Column, Count };
constexpr std::size_t kHashFacts = static_cast<std::size_t>(HashFact::Count);

// Vowels: how many of A, E, I, O, U. FirstHalf: 0 for A-M, 1 for N-Z. Dupes: 1 when a letter
// repeats. Column: 0 when the word starts in the left column, 1 in the right.
inline int HashValue(HashFact fact, std::string_view word, std::size_t start)
{
    switch (fact) {
    case HashFact::Vowels: {
        int count = 0;
        for (const char character : word) count += std::string_view("AEIOU").find(Upper(character)) != std::string_view::npos;
        return count;
    }
    case HashFact::FirstHalf:
        return word.empty() ? 0 : Upper(word.front()) > 'M';
    case HashFact::Dupes:
        for (std::size_t one = 0; one < word.size(); ++one) {
            for (std::size_t two = one + 1; two < word.size(); ++two) {
                if (Upper(word[one]) == Upper(word[two])) return 1;
            }
        }
        return 0;
    default:
        return start / kCharsPerRow >= kRowsPerColumn;
    }
}

struct HashClue {
    HashFact fact;
    int value;
};

// A fact that rules out at least one live word, any fact when none does. Count when the
// password is not on the field.
template <class Random>
HashClue ChooseHash(const Snapshot& field, std::string_view password, const Positions& rejected, Random&& random)
{
    const auto length = password.size();
    std::size_t passwordStart = kSlots;
    std::vector<std::size_t> live;
    for (const auto start : WordStarts(field, length)) {
        const std::string_view word(field.data() + start, length);
        if (word == password) passwordStart = start;
        else if (!rejected[start]) live.push_back(start);
    }
    if (passwordStart == kSlots) return {HashFact::Count, 0};

    std::vector<HashFact> useful;
    for (std::size_t index = 0; index < kHashFacts; ++index) {
        const auto fact = static_cast<HashFact>(index);
        const int value = HashValue(fact, password, passwordStart);
        for (const auto start : live) {
            if (HashValue(fact, std::string_view(field.data() + start, length), start) != value) {
                useful.push_back(fact);
                break;
            }
        }
    }
    const auto fact = useful.empty() ? static_cast<HashFact>(random(kHashFacts)) : useful[random(useful.size())];
    return {fact, HashValue(fact, password, passwordStart)};
}

// Picks up to count password positions to reveal. Among the positions that still tell some
// live word apart from the password, it takes the ones whose password letter the most live
// words share: the hint lights many words and only thins the field a little. Ties are random.
template <class Random>
std::vector<std::size_t> ChooseReveals(const Snapshot& field, std::string_view password,
                                       const Positions& rejected, const std::vector<std::size_t>& revealed,
                                       std::size_t count, Random&& random)
{
    const auto length = password.size();
    std::vector<std::string_view> live;
    for (const auto start : WordStarts(field, length)) {
        const std::string_view word(field.data() + start, length);
        if (word != password && !rejected[start]) live.push_back(word);
    }

    std::vector<std::size_t> picked;
    while (picked.size() < count) {
        std::vector<std::size_t> best;
        std::size_t bestShared = 0;
        for (std::size_t position = 0; position < length; ++position) {
            bool known = false;
            for (const auto done : revealed) known = known || done == position;
            for (const auto done : picked) known = known || done == position;
            if (known) continue;
            std::size_t shared = 0;
            for (const auto word : live) shared += word[position] == password[position];
            if (shared == live.size()) continue;  // Tells nothing.
            if (best.empty() || shared > bestShared) {
                best = {position};
                bestShared = shared;
            } else if (shared == bestShared) {
                best.push_back(position);
            }
        }
        if (best.empty()) break;
        picked.push_back(best[random(best.size())]);
    }
    return picked;
}

// The letters of every word that match the password at a revealed position.
inline Positions RevealedGlyphs(const Snapshot& field, std::string_view password,
                                const std::vector<std::size_t>& revealed)
{
    Positions result;
    for (const auto start : WordStarts(field, password.size())) {
        for (const auto position : revealed) {
            if (field[start + position] == password[position]) result.set(start + position);
        }
    }
    return result;
}

// Brightness of a breathing bracket at a time in milliseconds: a slow cosine from 1 down to
// low and back over period.
inline float Breath(unsigned long long milliseconds, unsigned period = 2600, float low = 0.55f)
{
    const float phase = static_cast<float>(milliseconds % period) / static_cast<float>(period);
    const float wave = 0.5f + 0.5f * std::cos(phase * 6.2831853f);
    return low + (1.0f - low) * wave;
}

// Dirt: junk the bug stirs as it burrows, travels under and comes up through. UfoLight: the UFO's
// two lights.
enum class Style {
    Normal, Junk, Hint, Rejected, Smiley, Reveal, Lucky, Exploit, ExploitRisk, Bug, Eyes, Ufo, Dirt, UfoLight, Arcade,
    // The Matrix: empty cells, rain and its letters.
    Blank, Rain, RainDim, RainHead, Letter
};
using RowStyles = std::array<Style, kCharsPerRow>;

struct Marks {
    Positions hints;
    Positions rejected;
    std::array<Style, kSlots> tokens{};  // Glyphs of live tokens in their style; Normal elsewhere.
    Positions revealed;
};

constexpr Style StyleOf(TokenKind kind)
{
    return kind == TokenKind::Lucky ? Style::Lucky
         : kind == TokenKind::Bug ? Style::Bug
         : kind == TokenKind::Eyes ? Style::Eyes
         : kind == TokenKind::Ufo ? Style::Ufo
         : IsArcadeToken(kind) ? Style::Arcade
         : IsRisky(kind) ? Style::ExploitRisk
         : IsExploit(kind) ? Style::Exploit : Style::Smiley;
}

// The glyphs of every token whose bonus is still unused and that is not asleep (a risky
// exploit that cannot be used right now), each in its own style.
inline std::array<Style, kSlots> TokenGlyphs(const std::vector<Token>& tokens, const Positions& used,
                                             const Positions& asleep = {})
{
    std::array<Style, kSlots> result{};
    for (const auto& token : tokens) {
        if (used[token.start] || asleep[token.start]) continue;
        for (std::size_t index = 0; index < LengthOf(token.kind); ++index) result[token.start + index] = StyleOf(token.kind);
        if (token.kind == TokenKind::Ufo) result[token.start + 1] = result[token.start + 3] = Style::UfoLight;
    }
    return result;
}

inline RowStyles StylesForRow(const Board& board, std::size_t row, const Marks& marks)
{
    RowStyles styles{};
    for (std::size_t column = 0; column < board[row].size(); ++column) {
        const auto position = row * kCharsPerRow + column;
        const bool letter = IsLetter(board[row][column]);
        if (marks.hints[position]) styles[column] = Style::Hint;
        else if (marks.tokens[position] != Style::Normal) styles[column] = marks.tokens[position];
        else if (!letter) styles[column] = Style::Junk;
        else if (marks.rejected[position]) styles[column] = Style::Rejected;
        else if (marks.revealed[position]) styles[column] = Style::Reveal;
    }
    return styles;
}

// Smileys and the letters they open share a colour that differs from both ink and hint.
constexpr Rgb SmileyColor(Rgb text, Rgb hint)
{
    Rgb best = kLilac;
    int bestDistance = -1;
    for (const auto candidate : {kLilac, kCyan, kAmber}) {
        if (candidate == hint) continue;
        const int toText = ColorDistanceSquared(candidate, text);
        const int toHint = ColorDistanceSquared(candidate, hint);
        const int distance = toText < toHint ? toText : toHint;
        if (distance > bestDistance) {
            best = candidate;
            bestDistance = distance;
        }
    }
    return best;
}

// The slot machine is gold, unless the terminal's own ink is close to gold (amber screens):
// then it takes whichever spare colour stands furthest from ink, hint and smiley.
constexpr Rgb LuckyColor(Rgb text, Rgb hint, Rgb smiley)
{
    if (ColorDistanceSquared(text, kGold) >= 150 * 150) return kGold;
    Rgb best = kCyan;
    int bestDistance = -1;
    for (const auto candidate : {kCyan, kLilac, kCoral}) {
        int distance = ColorDistanceSquared(candidate, text);
        for (const auto other : {hint, smiley}) {
            const int toOther = ColorDistanceSquared(candidate, other);
            if (toOther < distance) distance = toOther;
        }
        if (distance > bestDistance) {
            best = candidate;
            bestDistance = distance;
        }
    }
    return best;
}

// The preferred colour unless it is close to anything to avoid; then whichever candidate stands
// furthest from all of them.
template <std::size_t Candidates, std::size_t Avoided>
constexpr Rgb DistinctColor(Rgb preferred, const std::array<Rgb, Candidates>& candidates,
                            const std::array<Rgb, Avoided>& avoid)
{
    const auto nearest = [&](Rgb color) {
        int distance = 1 << 30;
        for (const auto other : avoid) {
            const int to = ColorDistanceSquared(color, other);
            if (to < distance) distance = to;
        }
        return distance;
    };
    if (nearest(preferred) >= 150 * 150) return preferred;
    Rgb best = preferred;
    int bestDistance = -1;
    for (const auto candidate : candidates) {
        const int distance = nearest(candidate);
        if (distance > bestDistance) {
            best = candidate;
            bestDistance = distance;
        }
    }
    return best;
}

// Exploits are cyan, the risky ones red, both kept apart from ink, hint and slot machine (on
// amber screens the slot machine is coral itself). A field holds one exploit at most.
constexpr Rgb ExploitColor(Rgb text, Rgb hint, Rgb lucky)
{
    return DistinctColor(kCyan, std::array<Rgb, 4>{kCyan, kLilac, kLime, kCoral}, std::array<Rgb, 3>{text, hint, lucky});
}

constexpr Rgb ExploitRiskColor(Rgb text, Rgb hint, Rgb lucky)
{
    return DistinctColor(kRed, std::array<Rgb, 4>{kRed, kLilac, kLime, kCyan}, std::array<Rgb, 3>{text, hint, lucky});
}

// Wild Wasteland: the bug is lime, the eyes lilac, each kept apart from ink, hint and slot machine.
constexpr Rgb BugColor(Rgb text, Rgb hint, Rgb lucky)
{
    return DistinctColor(kLime, std::array<Rgb, 4>{kLime, kCyan, kLilac, kGold}, std::array<Rgb, 3>{text, hint, lucky});
}

constexpr Rgb EyesColor(Rgb text, Rgb hint, Rgb lucky)
{
    return DistinctColor(kLilac, std::array<Rgb, 4>{kLilac, kCyan, kLime, kGold}, std::array<Rgb, 3>{text, hint, lucky});
}

// The neon ink the terminal wears after the UFO: one that differs from its own ink and its hint.
constexpr Rgb PongColor(Rgb text, Rgb hint, Rgb lucky)
{
    return DistinctColor(kCyan, std::array<Rgb, 4>{kCyan, kLime, kGold, kLilac}, std::array<Rgb, 3>{text, hint, lucky});
}

constexpr Rgb NeonInk(Rgb text, Rgb hint)
{
    return DistinctColor(kLilac, std::array<Rgb, 4>{kLilac, kCyan, kLime, kGold}, std::array<Rgb, 2>{text, hint});
}

// A fully saturated colour of a hue in turns (0 red, 1/3 green, 2/3 blue).
inline Rgb Hue(float turns)
{
    turns -= std::floor(turns);
    const float sixth = turns * 6.0f;
    const int sector = static_cast<int>(sixth) % 6;
    const int rise = static_cast<int>(std::lround((sixth - std::floor(sixth)) * 255.0f));
    const int fall = 255 - rise;
    switch (sector) {
    case 0: return {255, rise, 0};
    case 1: return {fall, 255, 0};
    case 2: return {0, 255, rise};
    case 3: return {0, fall, 255};
    case 4: return {rise, 0, 255};
    default: return {255, 0, fall};
    }
}

// The hue of a colour in turns; 0 for greys.
inline float HueOf(Rgb color)
{
    const int high = (std::max)({color.red, color.green, color.blue});
    const int low = (std::min)({color.red, color.green, color.blue});
    if (high == low) return 0.0f;
    const float span = static_cast<float>(high - low);
    float sixth = high == color.red ? static_cast<float>(color.green - color.blue) / span
                : high == color.green ? 2.0f + static_cast<float>(color.blue - color.red) / span
                : 4.0f + static_cast<float>(color.red - color.green) / span;
    if (sixth < 0) sixth += 6.0f;
    return sixth / 6.0f;
}

// The UFO's colour at a time in milliseconds: it sweeps smoothly back and forth through every hue
// but the ones near the terminal's ink, so it never melts into the text.
inline Rgb UfoColor(unsigned long long milliseconds, Rgb ink, unsigned period = 3000)
{
    constexpr float kept = 0.2f;  // Turns of hue left out on each side of the ink.
    const float phase = static_cast<float>(milliseconds % period) / static_cast<float>(period);
    const float wave = phase < 0.5f ? phase * 2.0f : 2.0f - phase * 2.0f;
    return Hue(HueOf(ink) + kept + wave * (1.0f - 2.0f * kept));
}

// After the UFO is clicked a front sweeps down the screen: rows behind it wear the new ink, the
// few just behind it glow toward white, the rest keep the old ink.
struct Sweep {
    bool newInk;
    float glow;
};

inline Sweep CascadeRow(std::size_t row, unsigned elapsed, unsigned duration)
{
    constexpr float trail = 3.0f;
    const float reach = static_cast<float>(kRowsPerColumn) + trail;
    const float front = elapsed >= duration ? reach : reach * static_cast<float>(elapsed) / static_cast<float>(duration);
    const float line = static_cast<float>(row % kRowsPerColumn);
    if (line >= front) return {false, 0.0f};
    const float behind = front - line;
    return {true, behind >= trail ? 0.0f : 1.0f - behind / trail};
}

// The ghost's phrase as the field shows it, in capitals with dots for spaces. When a run of its
// letters is as long as the words, the engine and the click would take it for a word, so then
// every letter stands apart: G.A.R.Y.
inline std::string GhostText(std::string_view phrase, std::size_t wordLength)
{
    std::string text;
    for (const char character : phrase) {
        text += IsLetter(character) ? Upper(character)
              : std::string_view("0123456789!?-.'").find(character) != std::string_view::npos ? character : '.';
    }
    std::size_t run = 0;
    bool clash = false;
    for (std::size_t index = 0; index <= text.size(); ++index) {
        if (index < text.size() && IsLetter(text[index])) {
            ++run;
            continue;
        }
        clash = clash || run == wordLength;
        run = 0;
    }
    if (!clash) return text;
    std::string apart;
    for (const char character : text) {
        apart += character;
        if (IsLetter(character)) apart += '.';
    }
    return apart;
}

// Whether text written at a row's column leaves every other bracket of the row opening (or not
// opening) a bonus as before. Letters end a bracket's reach, so text can cut a chain.
inline bool KeepsBrackets(const Snapshot& field, std::size_t row, std::size_t column, std::string_view text)
{
    if (column + text.size() > kCharsPerRow) return false;
    const auto before = RowOf(field, row);
    std::array<char, kCharsPerRow> changed{};
    before.copy(changed.data(), kCharsPerRow);
    text.copy(changed.data() + column, text.size());
    const std::string_view after(changed.data(), changed.size());
    for (std::size_t index = 0; index < kCharsPerRow; ++index) {
        if (HasClosingBracket(after, index) != HasClosingBracket(before, index)) return false;
    }
    return true;
}

// Where the ghost's text may flash: plain junk with no letter or bracket, no letter right before
// or after it in the field (words run on across rows), a glyph away from every token in apart,
// not on the row the cursor is on, and leaving the row's brackets as they were.
inline std::vector<std::size_t> GhostSpots(const Snapshot& field, std::string_view text, const Positions& apart,
                                           std::size_t cursorRow = kRows)
{
    std::vector<std::size_t> spots;
    const auto length = text.size();
    if (!length || length > kCharsPerRow) return spots;
    for (std::size_t row = 0; row < kRows; ++row) {
        if (row == cursorRow) continue;
        for (std::size_t column = 0; column + length <= kCharsPerRow; ++column) {
            const auto slot = row * kCharsPerRow + column;
            bool plain = true;
            for (std::size_t index = 0; index < length && plain; ++index) {
                plain = !IsLetter(field[slot + index]) && !IsBracket(field[slot + index]);
            }
            if (!plain || (slot && IsLetter(field[slot - 1])) ||
                (slot + length < kSlots && IsLetter(field[slot + length]))) {
                continue;
            }
            if (KeepsApart(apart, row, column, length) && KeepsBrackets(field, row, column, text)) spots.push_back(slot);
        }
    }
    return spots;
}

// The UFO's haul: every rejected word still on the field, then half of the words left after them
// (password included, rounded down; 2 of 5), picked at random among the duds. Returns their
// start slots; the password is never taken.
template <class Random>
std::vector<std::size_t> StolenWords(const Snapshot& field, std::string_view password, std::size_t wordLength,
                                     const Positions& rejected, Random&& random)
{
    std::vector<std::size_t> stolen;
    std::vector<std::size_t> duds;
    std::size_t left = 0;
    for (const auto start : WordStarts(field, wordLength)) {
        const bool isPassword = std::string_view(field.data() + start, wordLength) == password;
        if (!isPassword && rejected[start]) {
            stolen.push_back(start);
            continue;
        }
        ++left;
        if (!isPassword) duds.push_back(start);
    }
    for (std::size_t take = left / 2; take && !duds.empty(); --take) {
        const auto pick = random(duds.size());
        stolen.push_back(duds[pick]);
        duds.erase(duds.begin() + static_cast<std::ptrdiff_t>(pick));
    }
    return stolen;
}

// Every glyph of a row that is not a letter becomes a dot: the junk, its brackets and tokens go.
inline void DotJunk(Snapshot& field, std::size_t row)
{
    for (std::size_t column = 0; column < kCharsPerRow; ++column) {
        auto& glyph = field[row * kCharsPerRow + column];
        if (!IsLetter(glyph)) glyph = '.';
    }
}

// Whether the UFO's sweep (see CascadeRow) has passed a row of the field.
inline bool SweptPast(std::size_t row, unsigned elapsed, unsigned duration)
{
    return CascadeRow(row, elapsed, duration).newInk;
}

struct Rgba {
    float red;
    float green;
    float blue;
    float alpha;
};

using RowVertexColors = std::array<Rgba, (kAddressPrefix + kCharsPerRow) * 4>;
using FullRowStyles = std::array<Style, kAddressPrefix + kCharsPerRow>;  // The address included.

constexpr float kRejectedScale = 0.42f;
constexpr float kJunkScale = 0.70f;

// How our own glyphs (tokens, the bug's dirt, the UFO) are coloured; Science brackets and letters
// shown by a smiley never change. Calm leans the terminal's ink a little toward each token's own
// colour, Contrast shows that colour as it is, Vanilla gives them the ink and the junk's brightness,
// so only their shape and movement tell them apart.
enum class TokenLook { Calm, Contrast, Vanilla };
constexpr float kCalmTint = 0.35f;  // Calm: share of the token's own colour over the ink.

constexpr bool IsTokenStyle(Style style)
{
    return style == Style::Smiley || style == Style::Lucky || style == Style::Exploit ||
           style == Style::ExploitRisk || style == Style::Bug || style == Style::Dirt ||
           style == Style::Eyes || style == Style::Ufo || style == Style::UfoLight || style == Style::Arcade;
}

struct Look {
    float junk = kJunkScale;          // 1 leaves junk and addresses as bright as words.
    float rejected = kRejectedScale;
    float hint = 1.0f;                // Breathing: brightness of hint brackets.
    Rgb ufo = kLime;                  // The UFO's colour of the moment.
    bool ufoLit = false;              // Its lights are on (near white) or off (dim hull colour).
    float glow = 0.0f;                // The UFO's sweep: 1 turns the whole row white.
    TokenLook tokens = TokenLook::Contrast;
    float calm = kCalmTint;
};

constexpr Rgb Mix(Rgb a, Rgb b, float share)
{
    return {static_cast<int>(a.red + (b.red - a.red) * share + 0.5f), static_cast<int>(a.green + (b.green - a.green) * share + 0.5f),
            static_cast<int>(a.blue + (b.blue - a.blue) * share + 0.5f)};
}

constexpr Rgb kWhite{255, 255, 255};

inline RowVertexColors VertexColorsFull(const FullRowStyles& styles, Rgb normal, bool perGlyphRgb = true,
                                        Look look = {})
{
    RowVertexColors colors{};
    const auto accent = HintColor(normal);
    const auto smiley = SmileyColor(normal, accent);
    const auto lucky = LuckyColor(normal, accent, smiley);
    const auto exploit = ExploitColor(normal, accent, lucky);
    const auto risk = ExploitRiskColor(normal, accent, lucky);
    const auto bug = BugColor(normal, accent, lucky);
    const auto eyes = EyesColor(normal, accent, lucky);
    const auto pong = PongColor(normal, accent, lucky);
    for (std::size_t index = 0; index < styles.size(); ++index) {
        const auto style = styles[index];
        const bool token = IsTokenStyle(style);
        const bool vanilla = token && look.tokens == TokenLook::Vanilla;
        const float scale = vanilla ? look.junk
                          : style == Style::Rejected ? look.rejected
                          : style == Style::Junk ? look.junk
                          : style == Style::Hint ? look.hint
                          : style == Style::Dirt ? 0.75f
                          : style == Style::UfoLight && !look.ufoLit ? 0.45f
                          : style == Style::Blank ? 0.07f
                          : style == Style::RainDim ? 0.4f
                          : style == Style::Rain ? 0.75f : 1.0f;
        Rgba color{1.0f, 1.0f, 1.0f, scale};
        if (perGlyphRgb) {
            const auto rgb = style == Style::Hint ? accent
                           : style == Style::Smiley || style == Style::Reveal ? smiley
                           : style == Style::Lucky ? lucky
                           : style == Style::Exploit ? exploit
                           : style == Style::ExploitRisk ? risk
                           : style == Style::Bug || style == Style::Dirt ? bug
                           : style == Style::Eyes ? eyes
                           : style == Style::Arcade ? pong
                           : style == Style::RainHead ? Mix(normal, kWhite, 0.75f)
                           : style == Style::Letter ? Mix(normal, kWhite, 0.4f)
                           : style == Style::UfoLight && look.ufoLit ? Rgb{255, 255, 235}
                           : style == Style::Ufo || style == Style::UfoLight ? look.ufo : normal;
            const auto shown = !token || look.tokens == TokenLook::Contrast ? rgb
                             : vanilla ? normal : Mix(normal, rgb, look.calm);
            const auto channel = [&](int value) {
                const float lit = static_cast<float>(value) * scale / 255.0f;
                return lit + (1.0f - lit) * look.glow;
            };
            color = {channel(shown.red), channel(shown.green), channel(shown.blue), 1.0f};
        }
        for (std::size_t vertex = 0; vertex < 4; ++vertex) colors[index * 4 + vertex] = color;
    }
    return colors;
}

// Full mode: the tile tint is white and each glyph carries its own RGB (needs the patched
// TILE1002 pixel shader). Alpha mode: the stock shader only reads vertex alpha, so the tint
// keeps the terminal ink, RGB stays white and a dimmed glyph is only made fainter.
// The address column is not clickable, so it fades with the junk.
inline RowVertexColors VertexColors(const RowStyles& styles, Rgb normal, bool perGlyphRgb = true,
                                    Look look = {})
{
    FullRowStyles full{};
    for (std::size_t index = 0; index < full.size(); ++index) {
        full[index] = index < kAddressPrefix ? Style::Junk : styles[index - kAddressPrefix];
    }
    return VertexColorsFull(full, normal, perGlyphRgb, look);
}

// The Matrix (Wild Wasteland): for a while the field's 34 lines,
// their addresses included, become one screen of 38 x 17 glyphs, the left column of lines on the
// left, the right one on the right. Empty cells are a faint dot, never a space.
constexpr std::size_t kLineWidth = kAddressPrefix + kCharsPerRow;
constexpr std::size_t kScreenWidth = kLineWidth * kColumns;
constexpr std::size_t kScreenHeight = kRowsPerColumn;
constexpr std::size_t kScreenCells = kScreenWidth * kScreenHeight;
constexpr char kBlankGlyph = '.';

struct Screen {
    std::array<char, kScreenCells> glyphs{};
    std::array<Style, kScreenCells> styles{};

    void Put(std::size_t x, std::size_t y, char glyph, Style style)
    {
        if (x >= kScreenWidth || y >= kScreenHeight) return;
        glyphs[y * kScreenWidth + x] = glyph;
        styles[y * kScreenWidth + x] = style;
    }
};

inline Screen BlankScreen()
{
    Screen screen;
    screen.glyphs.fill(kBlankGlyph);
    screen.styles.fill(Style::Blank);
    return screen;
}

// The text of field line `row` (0 to 33) on the screen.
inline std::string ScreenLine(const Screen& screen, std::size_t row)
{
    const auto y = row % kRowsPerColumn;
    const auto x = row / kRowsPerColumn * kLineWidth;
    return std::string(screen.glyphs.data() + y * kScreenWidth + x, kLineWidth);
}

inline FullRowStyles ScreenStyles(const Screen& screen, std::size_t row)
{
    FullRowStyles styles{};
    const auto at = row % kRowsPerColumn * kScreenWidth + row / kRowsPerColumn * kLineWidth;
    for (std::size_t index = 0; index < kLineWidth; ++index) styles[index] = screen.styles[at + index];
    return styles;
}

// The screen as the field shows it now, from the 34 line texts: addresses and junk dim, words plain.
inline Screen ScreenOfLines(const std::array<std::string, kRows>& lines)
{
    Screen screen = BlankScreen();
    for (std::size_t row = 0; row < kRows; ++row) {
        const auto y = row % kRowsPerColumn;
        const auto x = row / kRowsPerColumn * kLineWidth;
        for (std::size_t index = 0; index < kLineWidth && index < lines[row].size(); ++index) {
            const char glyph = lines[row][index];
            screen.Put(x + index, y, glyph, index >= kAddressPrefix && IsLetter(glyph) ? Style::Normal : Style::Junk);
        }
    }
    return screen;
}

// --- The Matrix: green rain runs down the screen, eats the field, then its drops stick into
// WAKE UP over NEO; the rain dies away, the letters hold, and a last wash brings the field back.

struct BigLetter {
    char letter;
    std::size_t width;
    std::array<std::string_view, 5> rows;
};

constexpr std::array<BigLetter, 8> kBigFont{{
    {'W', 5, {"#...#", "#...#", "#.#.#", "##.##", "#...#"}},
    {'A', 4, {".##.", "#..#", "####", "#..#", "#..#"}},
    {'K', 4, {"#..#", "#.#.", "##..", "#.#.", "#..#"}},
    {'E', 3, {"###", "#..", "##.", "#..", "###"}},
    {'U', 4, {"#..#", "#..#", "#..#", "#..#", ".##."}},
    {'P', 4, {"###.", "#..#", "###.", "#...", "#..."}},
    {'N', 4, {"#..#", "##.#", "#.##", "#..#", "#..#"}},
    {'O', 4, {".##.", "#..#", "#..#", "#..#", ".##."}},
}};

// Where each word starts: WAKE fills the left column, UP opens the right one, so the gap between
// the columns is the space between the words. NE ends the left column and O opens the right.
struct BigWord {
    std::string_view text;
    std::size_t x;
    std::size_t y;
};
constexpr std::array<BigWord, 4> kMatrixWords{{{"WAKE", 0, 2}, {"UP", 20, 2}, {"NE", 11, 9}, {"O", 20, 9}}};

inline std::array<bool, kScreenCells> MatrixLetters()
{
    std::array<bool, kScreenCells> mask{};
    for (const auto& word : kMatrixWords) {
        auto x = word.x;
        for (const char letter : word.text) {
            for (const auto& big : kBigFont) {
                if (big.letter != letter) continue;
                for (std::size_t row = 0; row < 5; ++row) {
                    for (std::size_t column = 0; column < big.width; ++column) {
                        const auto cx = x + column;
                        const auto cy = word.y + row;
                        if (big.rows[row][column] == '#' && cx < kScreenWidth && cy < kScreenHeight) {
                            mask[cy * kScreenWidth + cx] = true;
                        }
                    }
                }
                x += big.width + 1;
            }
        }
    }
    return mask;
}

constexpr unsigned kMatrixLockMs = 2600;    // From here a drop passing a letter's cell sticks there.
constexpr unsigned kMatrixForceMs = 4800;   // Any letter cell still free is filled now.
constexpr unsigned kRainStopMs = 7000;      // No new drops after this.
constexpr unsigned kMatrixWashMs = 8800;    // The wash that brings the field back starts.
constexpr unsigned kMatrixMs = 10800;       // And the show is over.
constexpr unsigned kMatrixWashTimeMs = kMatrixMs - kMatrixWashMs;
constexpr unsigned kMatrixQuickWash = 4;    // A click washes the rain away this many times faster.
constexpr std::string_view kRainGlyphs = "0123456789:=*+-";

struct RainColumn {
    unsigned delay = 0;    // When its first drop starts.
    unsigned period = 0;   // Between drops.
    float speed = 0;       // Rows per second.
    float trail = 0;       // Glyphs behind the head.
};

struct MatrixRain {
    Screen original;
    std::array<RainColumn, kScreenWidth> columns{};
    std::array<char, kScreenCells> rain{};
    std::array<bool, kScreenCells> letter{};
    std::array<bool, kScreenCells> locked{};
    unsigned washAt = kMatrixWashMs;  // When the wash starts: sooner after a click.
    unsigned washSpeed = 1;
    bool quit = false;                // Washed away by a click.
};

// A click on the field: no new drops, and the wash starts now, kMatrixQuickWash times faster.
// Once the wash is under way it just runs on.
inline void QuitMatrix(MatrixRain& matrix, unsigned elapsed)
{
    if (matrix.quit || elapsed >= matrix.washAt) return;
    matrix.quit = true;
    matrix.washAt = elapsed;
    matrix.washSpeed = kMatrixQuickWash;
}

// When the field is whole again and the show is over.
inline unsigned MatrixEnd(const MatrixRain& matrix)
{
    return matrix.washAt + kMatrixWashTimeMs / matrix.washSpeed;
}

template <class Random>
MatrixRain StartMatrix(const Screen& original, Random&& random)
{
    MatrixRain matrix;
    matrix.original = original;
    matrix.letter = MatrixLetters();
    for (auto& column : matrix.columns) {
        column.delay = static_cast<unsigned>(random(1400));
        column.period = 900 + static_cast<unsigned>(random(900));
        column.speed = 14.0f + static_cast<float>(random(13));
        column.trail = 4.0f + static_cast<float>(random(6));
    }
    for (auto& glyph : matrix.rain) glyph = kRainGlyphs[random(kRainGlyphs.size())];
    return matrix;
}

template <class Random>
Screen MatrixFrame(MatrixRain& matrix, unsigned elapsed, Random&& random)
{
    Screen screen = BlankScreen();
    for (std::size_t x = 0; x < kScreenWidth; ++x) {
        const auto& column = matrix.columns[x];
        // The first drop eats the field; later drops fall on the dark.
        const float first = elapsed >= column.delay ? static_cast<float>(elapsed - column.delay) * column.speed / 1000.0f : -1.0f;
        const unsigned washFrom = matrix.washAt + column.delay / 2 / matrix.washSpeed;
        const float wash = elapsed >= washFrom
                               ? static_cast<float>(elapsed - washFrom) * column.speed * static_cast<float>(matrix.washSpeed) / 1000.0f
                               : -1.0f;
        const unsigned rainStop = (std::min)(kRainStopMs, matrix.washAt);
        for (std::size_t y = 0; y < kScreenHeight; ++y) {
            const auto cell = y * kScreenWidth + x;
            const float row = static_cast<float>(y);
            // The nearest drop head at or below this cell.
            float behind = 1e9f;
            for (unsigned start = column.delay; start <= elapsed && start < rainStop; start += column.period) {
                const float head = static_cast<float>(elapsed - start) * column.speed / 1000.0f;
                if (head >= row) behind = (std::min)(behind, head - row);
            }
            const bool head = behind < 1.0f;
            if (head) matrix.rain[cell] = kRainGlyphs[random(kRainGlyphs.size())];
            else if (behind < column.trail && random(10) == 0) matrix.rain[cell] = kRainGlyphs[random(kRainGlyphs.size())];
            if (matrix.letter[cell] && !matrix.locked[cell] && elapsed >= kMatrixLockMs &&
                (head || elapsed >= kMatrixForceMs)) {
                matrix.locked[cell] = true;
            }

            if (wash >= 0 && row < wash) {
                if (row + 1.0f >= wash) screen.Put(x, y, kRainGlyphs[random(kRainGlyphs.size())], Style::RainHead);
                else screen.Put(x, y, matrix.original.glyphs[cell], matrix.original.styles[cell]);
            } else if (matrix.locked[cell]) {
                screen.Put(x, y, matrix.rain[cell], Style::Letter);
            } else if (head) {
                screen.Put(x, y, matrix.rain[cell], Style::RainHead);
            } else if (behind < column.trail) {
                screen.Put(x, y, matrix.rain[cell], behind * 2 < column.trail ? Style::Rain : Style::RainDim);
            } else if (row > first) {
                screen.Put(x, y, matrix.original.glyphs[cell], matrix.original.styles[cell]);
            }
        }
    }
    return screen;
}

}
