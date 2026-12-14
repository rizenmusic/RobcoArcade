#pragma once

#include "Settings.h"
#include "ArcadeControls.h"
#include "SectorZero.h"
#include "Lucky21.h"
#include "FeralHorde.h"
#include "Helios.h"
#include "Bankshot.h"

namespace sth {

struct RenderedRow {
    const void* geometry = nullptr;
    hints::Rgba* colors = nullptr;
    hints::Rgba ink{};      // The tile's own tint; ours is white while glyphs carry the colour.
    bool inkKnown = false;
};

// The stock vertex-colour tile program ignores vertex RGB (see TileShaderPatch.h). Swap its
// D3D handle for the same program that also multiplies RGB, but only when the loaded program
// is the stock one; anything else (a shader mod, an unexpected layout) falls back to alpha.
enum class ColorMode { Unknown, PerGlyphRgb, AlphaOnly };

struct ShaderSwap {
    ColorMode mode = ColorMode::Unknown;
    IDirect3DPixelShader9* ours = nullptr;
};

extern ShaderSwap shaderSwap;

// HackingMenu::DoClick as it was before our hook; null while the hook is not in place.
using DoClickFunction = void (__thiscall*)(Menu*, int, Tile*);
extern DoClickFunction stockDoClick;
using DoIdleFunction = void (__thiscall*)(Menu*);
extern DoIdleFunction stockDoIdle;

// Tokens are written into the field's text while the terminal is still typing it out.
struct Planting {
    const Menu* menu = nullptr;
    bool tried = false;
    const void* firstLine = nullptr;
    std::vector<hints::Token> tokens;
    bool anomalyKnown = false;          // The anomaly is chosen even when no token is planted.
    hints::Anomaly anomaly = hints::Anomaly::None;
    hints::TokenKind direct = hints::TokenKind::Count;
    bool gridHidden = false;
    std::string bugUnder;               // The junk the bug covers.
};

extern Planting planting;

// Which frame a token shows and when it switches next (GetTickCount).
struct FaceState {
    bool grimace = false;   // Not at rest: a smiley's grimace, or the slot machine's reels.
    bool stopped = false;   // Its glyphs were changed by someone else: leave them alone.
    DWORD next = 0;
    int spin = 0;           // Reel steps left in the slot machine's current spin.
    hints::Gaze gaze = hints::Gaze::Left;  // Where watching eyes look.
    hints::FrameSettle settle;             // The eyes' look, held a moment before it changes.
};

// The arcade's pool on our layer (takeover.xml): the stage, shaken as a whole, and its pieces;
// the ink probe (a label in the menu's colour) and the glyph probe (where a glyph's ink sits).
struct ArcadeTiles {
    Tile* root = nullptr;
    Tile* stage = nullptr;
    Tile* ink = nullptr;
    Tile* probe = nullptr;
    Tile* title = nullptr;
    std::string attemptsText;
    float squaresVisible = 0;
    bool fullscreen = false;
    float savedX = 0, savedY = 0, savedWidth = 0, savedHeight = 0;
    std::array<Tile*, arcade::kBoxes> boxes{};
    std::array<Tile*, arcade::kBeams> beams{};
    std::array<Tile*, arcade::kBackGlyphs> back{};
    std::array<Tile*, arcade::kFrontGlyphs> front{};
    std::array<Tile*, arcade::kLabels> labels{};
};

// A whole-screen show: the field's lines are saved and the screen drawn over them, addresses too,
// until it ends and the lines go back exactly as they were.
struct Takeover {
    Show show = Show::None;
    bool layered = false;   // Drawn on our own layer; else over the field's lines (no layer file).
    bool winSubmitted = false;
    DWORD start = 0;
    DWORD drawn = 0;
    std::array<std::string, hints::kRows> saved;
    hints::Screen screen;
    hints::MatrixRain matrix;
    pong::Game pong;
    decrypt::Game decrypt;
    sector::Game sectorZero;
    lucky21::Game lucky;
    controls::Input input;
    int skill = 2; // Snapshot for both the instructions and the round.
    bool arcadePad = false;
    bool cancelOnB = false;
    helios::Game heliosGame;
    bankshot::Game bankshotGame;
    horde::Game feralHorde;
    float width = 0, height = 0;
    ArcadeTiles tiles;      // The arcade's pool while a game runs.
    // Where a glyph's ink sits in its tile, from the tile's centre (measured on the probe).
    bool glyphKnown = false;
    float glyphX = 0;
    float glyphY = 0;
    bool inkKnown = false;
    hints::Rgb ink{26, 255, 128};
    // The field's glyphs in court pixels, for the cursor: each line's left edge and middle, and
    // a glyph's width. The core heads for the glyph under the cursor.
    std::array<float, hints::kRows> lineX{};
    std::array<float, hints::kRows> lineY{};
    float glyphWidth = 0;
    arcade::Pointer pointer;
    arcade::Bounds bounds{};
    arcade::RoundClock clock;
    float gain = 1.0f;
    float sectorMouseDx = 0;
    hints::Cursor glyph;
    // Feral Horde audio state: looping weapon handle (Minigun / Flamer) and rate-limit timestamps.
    SoundHandle hordeLoop{};
    std::uint32_t hordeLoopForm = 0;
    unsigned hordeLastHitSfx = 0;
    unsigned hordeLastDeathSfx = 0;
    unsigned hordeLastTelegraphSfx = 0;
    unsigned hordeLastGeigerSfx = 0;
    unsigned hordeLastShotSfx = 0;
    unsigned hordeLastTurretSfx = 0;
};

// The crawling bug's life: crawl a few steps, burrow, travel under the junk, come up elsewhere.
struct Burrow {
    bool under = false;
    int stepsLeft = 0;      // Calm steps before it digs in again.
    DWORD stunUntil = 0;    // Frozen under the cursor until then, then it flees underground.
    DWORD surfacedAt = 0;
    std::size_t from = 0;   // Where it went down and where it comes up.
    std::size_t to = 0;
    DWORD leftAt = 0;
    DWORD upAt = 0;
};

constexpr DWORD kStirMs = 350;       // The junk stirs this long before the bug comes up.
constexpr DWORD kDirtMs = 500;       // And where it went down, this long.

struct Session {
    const Menu* menu = nullptr;
    const Tile* firstRow = nullptr;
    const LogNode* logTail = nullptr;
    unsigned attempts = 0;
    std::size_t limit = 0;
    hints::Positions initialHints;
    hints::Positions rejected;
    hints::Snapshot originalBoard{};
    std::string password;               // Empty when it could not be read safely.
    std::vector<hints::Token> tokens;
    std::vector<FaceState> faces;       // One per token.
    hints::Positions tokensUsed;
    std::vector<std::size_t> reveals;   // Password letter positions opened by smileys.
    // Added to the stock reward when the terminal is hacked (($_$), jackpots); never paid on
    // its own, so walking out and back in farms nothing.
    float bonusXp = 0.0f;
    float riskXp = 0.0f;  // OVERCLOCK and ZERO-DAY: paid only when a typed word cracks the field.
    hints::Anomaly anomaly = hints::Anomaly::None;
    bool quippedMiss = false;
    bool quippedLastTry = false;
    // PEEK's log line, purged once its time is up.
    const Tile* peekTile = nullptr;
    std::string peekLine;
    DWORD peekDue = 0;
    std::string bugUnder;               // The junk under the crawling bug, put back as it moves.
    Burrow burrow;
    bool neon = false;                  // The UFO was clicked: the terminal wears a neon ink.
    DWORD cascadeStart = 0;
    // What the UFO takes, line by line as its sweep passes.
    bool abducting = false;
    std::size_t linesTaken = 0;
    std::vector<std::size_t> stolen;    // Start slots of the words it takes.
    // The ghost: when it shows (0 once it has), where, what it wrote and what lay there.
    DWORD ghostDue = 0;
    DWORD ghostEnd = 0;                 // Non-zero while the text is on the field.
    std::size_t ghostSlot = 0;
    std::string ghostText;
    std::string ghostUnder;
    // The watching eyes: each word's mood (by start slot), the word under the cursor and since
    // when, and a short look after a click (a dud gone, attempts back, a miss).
    std::vector<std::pair<std::size_t, hints::EyesMood>> eyesMoods;
    std::size_t eyesHover = hints::kSlots;
    DWORD eyesHoverSince = 0;
    std::string_view eyesFlash;
    DWORD eyesFlashUntil = 0;
    std::array<RenderedRow, hints::kRows> rendered{};
    DWORD matrixDue = 0;                // When the Matrix comes, 0 once it has (or never).
    Show arcadeDue = Show::None;        // One pending invitation, from direct launch or an arcade token.
    Takeover takeover;
};

extern Session session;

// Our own layer of 34 lines (menus\RobCoArcade\takeover.xml), read once into the field's
// rect of each hacking menu. A show draws there while the field's own text is hidden, so the
// engine and the show never touch the same tile and the field needs no saving. The layer dies
// with the menu; its colours are kept here so ColorRow keeps owning the glyph colours it made.
struct Layer {
    const Menu* menu = nullptr;
    bool tried = false;
    std::array<RenderedRow, hints::kRows> rendered{};
};

extern Layer layer;

// Appends lines to the terminal log; each message wraps at iLogWidth like the stock ones.
struct LogLines {
    std::vector<std::string> lines;

    void Echo(std::string_view text) { lines.push_back(">" + std::string(text)); }
    void Say(const std::string& text)
    {
        for (auto& line : hints::WrapLog(text, static_cast<std::size_t>(config.logWidth))) {
            lines.push_back(std::move(line));
        }
    }
    void Send(Menu* menu) const
    {
        if (lines.empty()) return;
        std::vector<const char*> pointers;
        for (const auto& line : lines) pointers.push_back(line.c_str());
        CallThis<void>(kScrollLog, menu, static_cast<unsigned>(pointers.size()), pointers.data());
    }
};

} // namespace sth
