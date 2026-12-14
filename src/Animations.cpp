#include "Runtime.h"

namespace sth {

// Writes one frame of a token into its row's text. False when the glyphs there are no frame of
// the token any more (another mod rewrote the row): that token is then left alone for good.
bool ShowFrame(const Menu* menu, std::size_t index, std::string_view wanted, bool rebuildNow)
{
    const auto& token = session.tokens[index];
    auto& face = session.faces[index];
    if (face.stopped) return false;
    Tile* tile = nullptr;
    if (!GridLine(menu, token.start / hints::kCharsPerRow, &tile)) return false;
    const auto value = FindValue(tile, kString);
    if (!value || !value->string || !IsRowText(value->string)) return false;

    std::string text(value->string);
    const auto at = hints::kAddressPrefix + token.start % hints::kCharsPerRow;
    const auto length = hints::LengthOf(token.kind);
    const auto shown = std::string_view(text).substr(at, length);
    if (!hints::IsTokenFrame(token.kind, shown) || wanted.size() != length) {
        face.stopped = true;
        return false;
    }
    face.grimace = wanted != hints::FramesOf(token.kind).rest;
    if (shown == wanted) return false;
    wanted.copy(text.data() + at, length);
    CallThis<void>(kTileSetString, tile, static_cast<unsigned>(kString), text.c_str(), true);
    // The new text gets a new shape only at the game's next tile update, which comes after this
    // callback, so for one frame the row would be drawn without our colours. Running that
    // update now builds the shape here, and Update colours it before the frame is drawn.
    // Not from inside a click, which the game handles in the middle of its own menu update.
    if (rebuildNow) reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
    return true;
}

bool ShowFace(const Menu* menu, std::size_t index, bool grimace, bool rebuildNow)
{
    const auto& frames = hints::FramesOf(session.tokens[index].kind);
    return ShowFrame(menu, index, grimace ? frames.alt : frames.rest, rebuildNow);
}

DWORD FacePause(bool grimace)
{
    return grimace ? 250 + static_cast<DWORD>(Random(450)) : 1500 + static_cast<DWORD>(Random(2500));
}

// Exploits glitch: a short flick, more often than a face.
DWORD GlitchPause(bool glitched)
{
    return glitched ? 90 + static_cast<DWORD>(Random(120)) : 700 + static_cast<DWORD>(Random(1600));
}

// One reel position on the way: random digits, never a letter or a bracket.
std::string ReelFrame()
{
    std::string frame = "[000]";
    for (std::size_t reel = 1; reel <= 3; ++reel) frame[reel] = static_cast<char>('0' + Random(10));
    return frame;
}

// Moves a slot machine on: it rests on [777] for a while, then spins its reels for half a
// second and lands on [777] again.
bool AnimateSlot(const Menu* menu, std::size_t index, DWORD now)
{
    auto& face = session.faces[index];
    if (!face.spin) {
        face.spin = 6 + static_cast<int>(Random(4));
    }
    --face.spin;
    if (face.spin) {
        face.next = now + 70 + static_cast<DWORD>(Random(40));
        return ShowFrame(menu, index, ReelFrame());
    }
    face.next = now + 2500 + static_cast<DWORD>(Random(3500));
    return ShowFace(menu, index, false);
}

// The field row and glyph under the cursor (mouse or gamepad), the tile the stock DoInGame reads.
hints::Cursor CursorOn(const Menu* menu)
{
    const auto manager = *reinterpret_cast<const void* const*>(kHackingInterface);
    const auto tile = manager ? Read<const Tile*>(manager, kOverTileTargetOffset) : nullptr;
    if (!tile || Read<const Tile*>(tile, kTileParentOffset) != Read<const Tile*>(menu, kPasswordRectOffset)) return {};
    const auto row = static_cast<int>(GetFloat(tile, kListIndex) +
                                      GetFloat(tile, kColumn) * static_cast<float>(hints::kRowsPerColumn));
    if (row < 0 || row >= static_cast<int>(hints::kRows)) return {};
    const int glyph = CallThis<int>(kGetSelectedTileIndex, menu);
    if (glyph < 0 || glyph >= static_cast<int>(hints::kAddressPrefix + hints::kCharsPerRow)) return {};
    return {true, static_cast<std::size_t>(row), static_cast<std::size_t>(glyph)};
}

bool CursorOnGlyphs(hints::Cursor cursor, std::size_t start, std::size_t length)
{
    const auto column = start % hints::kCharsPerRow + hints::kAddressPrefix;
    return cursor.over && cursor.row == start / hints::kCharsPerRow && cursor.glyph >= column &&
           cursor.glyph < column + length;
}

// After we change the field, the stock DoInGame takes the entry text afresh from the glyph under
// the cursor (it only does so when the cursor moves, and keeps an entry that matches). Not right
// after a click, which keeps the entry clear until the cursor moves.
void RefreshEntry(Menu* menu)
{
    if (!Read<bool>(menu, kSuppressEntryOffset)) Write<const Tile*>(menu, kLastTargetOffset, nullptr);
}

// Writes the field's glyphs of one row into its tile, keeping the address.
void WriteRow(Tile* tile, const hints::Snapshot& field, std::size_t row)
{
    std::string text(GetString(tile));
    if (!IsRowText(text)) return;
    std::memcpy(text.data() + hints::kAddressPrefix, field.data() + row * hints::kCharsPerRow, hints::kCharsPerRow);
    CallThis<void>(kTileSetString, tile, static_cast<unsigned>(kString), text.c_str(), true);
}

// The field around the bug: its rows, the field as shown and without the bug, the glyphs of the
// other tokens (to keep a glyph away from) and the glyphs it must not cover (used brackets, the
// glyph under the cursor). False when the field cannot be read or the bug is not where it was.
struct BugGround {
    std::array<Tile*, hints::kRows> rows{};
    hints::Snapshot field{};
    hints::Snapshot bare{};
    hints::Positions apart;
    hints::Positions avoid;
};

bool ReadGround(const Menu* menu, std::size_t index, hints::Cursor cursor, BugGround& ground)
{
    const auto& token = session.tokens[index];
    const auto length = hints::LengthOf(token.kind);
    hints::Board board{};
    if (!ReadBoard(menu, ground.rows, board)) return false;
    ground.field = hints::CopyBoard(board);
    ground.bare = ground.field;
    if (!session.burrow.under) {
        if (!hints::IsTokenFrame(token.kind, std::string_view(ground.field.data() + token.start, length)) ||
            session.bugUnder.size() != length) {
            session.faces[index].stopped = true;
            return false;
        }
        ground.bare = hints::Uncover(ground.field, token.start, session.bugUnder);
    }
    for (const auto& other : session.tokens) {
        if (&other == &token) continue;
        for (std::size_t glyph = 0; glyph < hints::LengthOf(other.kind); ++glyph) ground.apart.set(other.start + glyph);
    }
    ground.avoid = UsedBonuses(menu);
    if (cursor.over && cursor.glyph >= hints::kAddressPrefix) {
        ground.avoid.set(cursor.row * hints::kCharsPerRow + cursor.glyph - hints::kAddressPrefix);
    }
    return true;
}

void RebuildTiles()
{
    reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
}

// The bug steps to another spot of its row or column; its legs move with every step.
bool StepBug(const Menu* menu, std::size_t index, BugGround& ground, std::size_t to)
{
    auto& token = session.tokens[index];
    auto& face = session.faces[index];
    const auto& frames = hints::FramesOf(token.kind);
    const auto frame = face.grimace ? frames.rest : frames.alt;
    const auto from = token.start / hints::kCharsPerRow;
    hints::MoveToken(ground.field, token, session.bugUnder, to, frame);
    face.grimace = frame != frames.rest;
    const auto row = token.start / hints::kCharsPerRow;
    WriteRow(ground.rows[from], ground.field, from);
    if (row != from) WriteRow(ground.rows[row], ground.field, row);
    RebuildTiles();
    (void)menu;
    return true;
}

// The bug digs in: the junk it covered comes back and it travels underground to a spot nearby, or,
// in a panic, far from the cursor. False when there is nowhere to go.
bool BurrowBug(const Menu* menu, std::size_t index, hints::Cursor cursor, bool panic, DWORD now)
{
    BugGround ground;
    if (!ReadGround(menu, index, cursor, ground)) return false;
    const auto& token = session.tokens[index];
    auto avoid = ground.avoid;
    for (std::size_t glyph = 0; glyph < hints::LengthOf(token.kind); ++glyph) avoid.set(token.start + glyph);
    const auto spots = hints::EmergeSpots(ground.bare, token.kind, ground.apart, avoid);
    const auto there = cursor.over ? hints::CursorPoint(cursor) : hints::SlotPoint(token.start);
    const auto to = hints::ChooseBurrow(spots, token.start, token.kind, panic, there, Random);
    if (to == token.start) return false;

    const auto row = token.start / hints::kCharsPerRow;
    WriteRow(ground.rows[row], ground.bare, row);
    RebuildTiles();
    auto& burrow = session.burrow;
    const float length = static_cast<float>(hints::LengthOf(token.kind));
    const float distance = hints::GridDistance(hints::SlotPoint(token.start, length), hints::SlotPoint(to, length));
    const auto travel = static_cast<DWORD>(std::clamp(distance * 70.0f, 450.0f, 1200.0f));
    burrow.under = true;
    burrow.stunUntil = 0;
    burrow.from = token.start;
    burrow.to = to;
    burrow.leftAt = now;
    burrow.upAt = now + travel + kStirMs;
    session.bugUnder.clear();
    return true;
}

// The bug comes up where it dug to, or at the free spot nearest to it if that one was taken
// meanwhile (a used bracket, the cursor). It stays down a little longer when there is none.
bool SurfaceBug(const Menu* menu, std::size_t index, hints::Cursor cursor, DWORD now)
{
    auto& burrow = session.burrow;
    BugGround ground;
    if (!ReadGround(menu, index, cursor, ground)) return false;
    auto& token = session.tokens[index];
    const auto length = hints::LengthOf(token.kind);
    const auto spots = hints::EmergeSpots(ground.bare, token.kind, ground.apart, ground.avoid);
    if (spots.empty()) {
        burrow.upAt = now + 300;
        return false;
    }
    std::size_t to = spots.front();
    const auto target = hints::SlotPoint(burrow.to);
    for (const auto spot : spots) {
        if (hints::GridDistance(hints::SlotPoint(spot), target) < hints::GridDistance(hints::SlotPoint(to), target)) {
            to = spot;
        }
    }
    token.start = to;
    session.bugUnder.assign(ground.bare.data() + to, length);
    hints::FramesOf(token.kind).rest.copy(ground.field.data() + to, length);
    const auto row = to / hints::kCharsPerRow;
    WriteRow(ground.rows[row], ground.field, row);
    RebuildTiles();
    burrow.under = false;
    burrow.stepsLeft = 3 + static_cast<int>(Random(4));
    burrow.surfacedAt = now;
    auto& face = session.faces[index];
    face.grimace = false;
    face.next = now + 400 + static_cast<DWORD>(Random(400));
    return true;
}

// The crawling bug. Calm, it takes a step every couple of seconds and after a few steps burrows
// and comes up nearby. With the cursor near it panics: it scurries away from it, quick, and often
// dives underground to come up far away. With the cursor on it, it freezes for a moment (the
// time to click) and then flees underground.
bool AnimateBug(const Menu* menu, std::size_t index, hints::Cursor cursor, bool live, DWORD now)
{
    auto& burrow = session.burrow;
    auto& face = session.faces[index];
    const auto& token = session.tokens[index];
    const auto length = hints::LengthOf(token.kind);
    if (burrow.under) return static_cast<LONG>(now - burrow.upAt) >= 0 && SurfaceBug(menu, index, cursor, now);
    if (!live) {
        burrow.stunUntil = 0;
        return false;
    }
    if (!burrow.surfacedAt) {
        burrow.surfacedAt = now;
        burrow.stepsLeft = 3 + static_cast<int>(Random(4));
    }

    if (CursorOnGlyphs(cursor, token.start, length)) {
        if (!burrow.stunUntil) burrow.stunUntil = now + 550 + static_cast<DWORD>(Random(300));
        if (static_cast<LONG>(now - burrow.stunUntil) < 0) return false;
        burrow.stunUntil = 0;
        return BurrowBug(menu, index, cursor, true, now);
    }
    burrow.stunUntil = 0;

    const float length0 = static_cast<float>(length);
    const bool nearby = cursor.over &&
                      hints::GridDistance(hints::CursorPoint(cursor), hints::SlotPoint(token.start, length0)) <= 4.5f;
    if (!face.next) face.next = now + FacePause(false);
    if (static_cast<LONG>(now - face.next) < 0) return false;

    BugGround ground;
    if (!ReadGround(menu, index, cursor, ground)) return false;
    const auto spots = hints::CrawlSpots(ground.bare, token.start, token.kind, ground.apart, ground.avoid);
    if (nearby) {
        face.next = now + 200 + static_cast<DWORD>(Random(140));
        const bool mayDive = now - burrow.surfacedAt > 700;
        const auto step = hints::FleeStep(spots, token.start, token.kind, hints::CursorPoint(cursor));
        if (mayDive && (step == token.start || Random(100) < 30)) return BurrowBug(menu, index, cursor, true, now);
        return step != token.start && StepBug(menu, index, ground, step);
    }
    face.next = now + 1500 + static_cast<DWORD>(Random(1001));
    if (--burrow.stepsLeft <= 0 || spots.empty()) return BurrowBug(menu, index, cursor, false, now);
    return StepBug(menu, index, ground, spots[Random(spots.size())]);
}

// The junk the bug stirs: where it went down (for a moment), the two glyphs it is passing under on
// its way, and, flickering, the spot it is about to come up through.
hints::Positions BugDirt(DWORD now)
{
    hints::Positions dirt;
    const auto& burrow = session.burrow;
    if (!burrow.leftAt) return dirt;
    const auto bug = std::find_if(session.tokens.begin(), session.tokens.end(),
                                  [](const hints::Token& token) { return token.kind == hints::TokenKind::Bug; });
    if (bug == session.tokens.end()) return dirt;
    const auto length = hints::LengthOf(bug->kind);
    const auto since = now - burrow.leftAt;
    if (since < kDirtMs && (burrow.under || bug->start != burrow.from)) {
        for (std::size_t glyph = 0; glyph < length; ++glyph) dirt.set(burrow.from + glyph);
    }
    if (!burrow.under) return dirt;
    const auto travel = burrow.upAt - kStirMs - burrow.leftAt;
    if (since < travel) {
        const float lengthF = static_cast<float>(length);
        const auto from = hints::SlotPoint(burrow.from, lengthF);
        const auto to = hints::SlotPoint(burrow.to, lengthF);
        for (const float lag : {0.0f, 0.07f}) {
            const float t = std::clamp(static_cast<float>(since) / static_cast<float>(travel) - lag, 0.0f, 1.0f);
            const auto slot = hints::SlotAt({from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t});
            if (slot < hints::kSlots) dirt.set(slot);
        }
    } else if ((now / 90) % 2 == 0) {
        for (std::size_t glyph = 0; glyph < length; ++glyph) dirt.set(burrow.to + glyph);
    }
    return dirt;
}

// The centre of glyphs first to first + count of a row on the screen, and half their size, in the
// space of the menu nodes (x right, z up). Read from the glyph quads the font built and the text
// shape's world transform. False when the row's shape is not what ColorRow expects.
bool GlyphBox(const Tile* row, std::size_t first, std::size_t count, float& x, float& z, float& halfWidth,
              float& halfHeight)
{
    constexpr auto totalVertices = (hints::kAddressPrefix + hints::kCharsPerRow) * 4;
    const auto shape = RowShape(row);
    const auto geometry = shape ? Read<const void*>(shape, 0xB8) : nullptr;
    if (!geometry || Read<std::uint16_t>(geometry, 0x08) != totalVertices || first + count > totalVertices / 4) return false;
    const auto vertices = Read<const float*>(geometry, kVerticesOffset);
    if (!vertices) return false;
    const auto rotate = static_cast<const float*>(At(shape, kWorldRotateOffset));
    const auto translate = static_cast<const float*>(At(shape, kWorldTranslateOffset));
    const float scale = Read<float>(shape, kWorldScaleOffset);
    float left = 1e30f, right = -1e30f, bottom = 1e30f, top = -1e30f;
    for (std::size_t vertex = first * 4; vertex < (first + count) * 4; ++vertex) {
        const float* point = vertices + vertex * 3;
        const float worldX = translate[0] + scale * (rotate[0] * point[0] + rotate[1] * point[1] + rotate[2] * point[2]);
        const float worldZ = translate[2] + scale * (rotate[6] * point[0] + rotate[7] * point[1] + rotate[8] * point[2]);
        left = (std::min)(left, worldX);
        right = (std::max)(right, worldX);
        bottom = (std::min)(bottom, worldZ);
        top = (std::max)(top, worldZ);
    }
    x = (left + right) / 2;
    z = (bottom + top) / 2;
    halfWidth = (right - left) / 2;
    halfHeight = (top - bottom) / 2;
    return std::isfinite(x) && std::isfinite(z) && std::fabs(x) < 100000.0f && std::fabs(z) < 100000.0f;
}

// The start slot of the word under the cursor, kSlots when it is not on a word.
std::size_t HoveredWord(const Menu* menu, hints::Cursor cursor)
{
    if (!cursor.over || cursor.glyph < hints::kAddressPrefix || session.eyesMoods.empty()) return hints::kSlots;
    std::array<Tile*, hints::kRows> rows{};
    hints::Board board{};
    if (!ReadBoard(menu, rows, board)) return hints::kSlots;
    const auto field = hints::CopyBoard(board);
    auto slot = cursor.row * hints::kCharsPerRow + cursor.glyph - hints::kAddressPrefix;
    if (slot >= hints::kSlots || !hints::IsLetter(field[slot])) return hints::kSlots;
    while (slot && hints::IsLetter(field[slot - 1])) --slot;
    return slot;
}

// The mood of a word still in play; None for a rejected one or anything else.
hints::EyesMood MoodAt(std::size_t start)
{
    if (start >= hints::kSlots || session.rejected[start]) return hints::EyesMood::None;
    for (const auto& [word, mood] : session.eyesMoods) {
        if (word == start) return mood;
    }
    return hints::EyesMood::None;
}

// Where the watching eyes look: toward the cursor while it is on the field (the glyph under it,
// mouse or gamepad alike), a stare when it is on them, shut while it is off the field. The menu
// is drawn in its own space, apart from the cursor's (v12 log), so off the field there is nothing
// honest to look at. Over a word they show its mood after a moment's thought; right after a
// click they react to it; on the last attempt they dart about now and then.
// The look the eyes want now, and whether it comes at once (see hints::Settle).
std::pair<std::string_view, bool> EyesWant(const Menu* menu, std::size_t index, hints::Cursor cursor, DWORD now)
{
    const auto& token = session.tokens[index];
    auto& face = session.faces[index];
    const auto length = hints::LengthOf(token.kind);
    if (!cursor.over) {
        session.eyesHover = hints::kSlots;
        return {hints::kEyesShut, false};
    }
    if (!session.eyesFlash.empty() && static_cast<LONG>(now - session.eyesFlashUntil) < 0) return {session.eyesFlash, true};
    session.eyesFlash = {};
    if (CursorOnGlyphs(cursor, token.start, length)) return {hints::kEyesStare, false};

    // By the glyphs' places on the screen; by the field's grid when a row's shape cannot be read.
    const auto column = hints::kAddressPrefix + token.start % hints::kCharsPerRow;
    Tile* eyesRow = nullptr;
    Tile* cursorRow = nullptr;
    float eyesX = 0, eyesZ = 0, cursorX = 0, cursorZ = 0, unused = 0;
    if (GridLine(menu, token.start / hints::kCharsPerRow, &eyesRow) && GridLine(menu, cursor.row, &cursorRow) &&
        GlyphBox(eyesRow, column, length, eyesX, eyesZ, unused, unused) &&
        GlyphBox(cursorRow, cursor.glyph, 1, cursorX, cursorZ, unused, unused)) {
        face.gaze = hints::GazeToward(cursorX - eyesX, cursorZ - eyesZ, face.gaze);
    } else {
        const auto eyes = hints::SlotPoint(token.start, static_cast<float>(length));
        const auto at = hints::CursorPoint(cursor);
        face.gaze = hints::GazeToward((at.x - eyes.x) * 0.6f, eyes.y - at.y, face.gaze);
    }

    const auto word = HoveredWord(menu, cursor);
    if (word != session.eyesHover) {
        session.eyesHover = word;
        session.eyesHoverSince = now;
    }
    const auto mood = MoodAt(word);
    const auto thought = now - session.eyesHoverSince;
    if (mood != hints::EyesMood::None && thought >= hints::kEyesThinkMs) {
        return {hints::MoodFrame(mood, thought - hints::kEyesThinkMs, face.gaze == hints::Gaze::Left), true};
    }
    if (Read<unsigned>(menu, kAttemptsOffset) == 1) {
        const auto nervous = hints::NervousFrame(now);
        if (!nervous.empty()) return {nervous, true};
    }
    return {hints::GazeFrame(face.gaze), false};
}

// What the eyes show: the wanted look once it has held for a moment, so they never flicker.
std::string_view EyesLook(const Menu* menu, std::size_t index, hints::Cursor cursor, DWORD now)
{
    auto& face = session.faces[index];
    const auto [wanted, instant] = EyesWant(menu, index, cursor, now);
    const auto hold = hints::IsMoodFrame(face.settle.shown) ? hints::kEyesMoodHoldMs : hints::kEyesSettleMs;
    return hints::Settle(face.settle, wanted, now, instant, hold);
}

// Each word's mood for the eyes of this field; none without eyes or a readable password.
void SetEyesMoods(const Menu* menu)
{
    session.eyesMoods.clear();
    const bool eyes = std::any_of(session.tokens.begin(), session.tokens.end(),
                                  [](const hints::Token& token) { return token.kind == hints::TokenKind::Eyes; });
    if (!eyes || session.password.empty()) return;
    const auto length = session.password.size();
    const int honest = hints::HonestChance(config.eyes, ActorValue(kLuckActorValue));
    const auto formId = TerminalFormId(menu);
    for (const auto start : hints::WordStarts(session.originalBoard, length)) {
        const std::string_view word(session.originalBoard.data() + start, length);
        const auto mood = formId ? hints::MoodForTerminal(word, session.password, config.eyes, honest, formId)
                                 : hints::DrawMood(hints::ClassOf(word, session.password), config.eyes, honest, Random, Random);
        session.eyesMoods.push_back({start, mood});
    }
}

// The eyes' look after a click that cost an attempt, gave attempts back or took a dud away.
void EyesReact(const Menu* menu, unsigned attemptsBefore, unsigned wordsBefore)
{
    bool live = false;
    for (std::size_t index = 0; index < session.tokens.size(); ++index) {
        const auto& token = session.tokens[index];
        live = live || (token.kind == hints::TokenKind::Eyes && !session.tokensUsed[token.start] && !session.faces[index].stopped);
    }
    if (!live) return;
    const auto attempts = Read<unsigned>(menu, kAttemptsOffset);
    const auto words = Read<unsigned>(menu, kWordsRemainingOffset);
    const auto frame = attempts < attemptsBefore ? hints::kEyesWince
                     : attempts > attemptsBefore ? hints::kEyesWow
                     : words < wordsBefore ? hints::kEyesHappy : std::string_view{};
    if (frame.empty()) return;
    session.eyesFlash = frame;
    session.eyesFlashUntil = GetTickCount() + 1100;
}

// Lets each live token move now and then; asleep ones rest. Returns whether a row's text changed.
bool AnimateTokens(const Menu* menu, bool live, const hints::Positions& asleep, hints::Cursor cursor)
{
    bool changed = false;
    const DWORD now = GetTickCount();
    const auto hovered = EntryText(menu);
    for (std::size_t index = 0; index < session.tokens.size(); ++index) {
        const auto& token = session.tokens[index];
        auto& face = session.faces[index];
        if (face.stopped || session.tokensUsed[token.start]) continue;  // A used token keeps its last frame.
        if (token.kind == hints::TokenKind::Bug) {
            changed |= AnimateBug(menu, index, cursor, live, now);
            continue;
        }
        // The UFO's glyphs never change: its lights blink by colour (see Update).
        if (token.kind == hints::TokenKind::Ufo) continue;
        const bool moves = live && !asleep[token.start] &&
                           (token.kind == hints::TokenKind::Lucky || hints::IsAnomalyToken(token.kind) ||
                            hints::IsArcadeToken(token.kind) || config.grimaces);
        if (!moves) {
            face.spin = 0;
            if (face.grimace) changed |= ShowFace(menu, index, false);
            continue;
        }
        // Pulse arcade icons at a steady beat until the cursor lands on them.
        if (hints::IsArcadeToken(token.kind)) {
            if (static_cast<LONG>(now - face.next) < 0 || hints::IsTokenFrame(token.kind, hovered)) continue;
            changed |= ShowFace(menu, index, !face.grimace);
            face.next = now + (token.kind == hints::TokenKind::Pong ? 380 : 260);
            continue;
        }
        // The eyes follow the cursor every frame and stare once it is on them.
        if (token.kind == hints::TokenKind::Eyes) {
            changed |= ShowFrame(menu, index, EyesLook(menu, index, cursor, now));
            continue;
        }
        if (!face.next) face.next = now + FacePause(false);
        if (static_cast<LONG>(now - face.next) < 0) continue;
        // Hold still under the cursor, so the token matches the text the entry shows.
        if (hints::IsTokenFrame(token.kind, hovered)) continue;
        if (token.kind == hints::TokenKind::Lucky) {
            changed |= AnimateSlot(menu, index, now);
            continue;
        }
        changed |= ShowFace(menu, index, !face.grimace);
        face.next = now + (hints::IsExploit(token.kind) ? GlitchPause(face.grimace) : FacePause(face.grimace));
    }
    return changed;
}

// The ghost's text goes back to the junk that was there, if the row still shows it. Inside a click
// the tiles are rebuilt by the game's own update right after.
void Unhaunt(Menu* menu, bool rebuildNow)
{
    if (!session.ghostEnd) return;
    session.ghostEnd = 0;
    Tile* tile = nullptr;
    if (!GridLine(menu, session.ghostSlot / hints::kCharsPerRow, &tile)) return;
    std::string text(GetString(tile));
    const auto at = hints::kAddressPrefix + session.ghostSlot % hints::kCharsPerRow;
    if (!IsRowText(text) || text.compare(at, session.ghostText.size(), session.ghostText) != 0) return;
    text.replace(at, session.ghostUnder.size(), session.ghostUnder);
    CallThis<void>(kTileSetString, tile, static_cast<unsigned>(kString), text.c_str(), true);
    if (rebuildNow) reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
    RefreshEntry(menu);
}

// The ghost in the machine: once per field, a few seconds in, a phrase flashes in the junk and
// fades back. It goes at once when the cursor comes onto its row. Returns whether a row changed.
bool Haunt(Menu* menu, hints::Cursor cursor)
{
    const DWORD now = GetTickCount();
    if (session.ghostEnd) {
        if (static_cast<LONG>(now - session.ghostEnd) < 0 &&
            !(cursor.over && cursor.row == session.ghostSlot / hints::kCharsPerRow)) {
            return false;
        }
        Unhaunt(menu);
        return true;
    }
    if (!session.ghostDue || static_cast<LONG>(now - session.ghostDue) < 0) return false;
    std::array<Tile*, hints::kRows> rows{};
    hints::Board board{};
    if (!ReadBoard(menu, rows, board)) return false;
    const auto field = hints::CopyBoard(board);
    hints::Positions apart;
    for (const auto& token : session.tokens) {
        for (std::size_t glyph = 0; glyph < hints::LengthOf(token.kind); ++glyph) apart.set(token.start + glyph);
    }
    const auto wordLength = Read<unsigned>(menu, kWordLengthOffset);
    std::vector<std::size_t> order(config.ghostTexts.size());
    for (std::size_t index = 0; index < order.size(); ++index) order[index] = index;
    std::shuffle(order.begin(), order.end(), rng);
    for (const auto index : order) {
        const auto text = hints::GhostText(config.ghostTexts[index], wordLength);
        const auto spots = hints::GhostSpots(field, text, apart, cursor.over ? cursor.row : hints::kRows);
        if (spots.empty()) continue;
        const auto slot = spots[Random(spots.size())];
        auto haunted = field;
        text.copy(haunted.data() + slot, text.size());
        const auto row = slot / hints::kCharsPerRow;
        session.ghostDue = 0;
        session.ghostEnd = now + static_cast<DWORD>(config.ghostDurationMs);
        session.ghostSlot = slot;
        session.ghostText = text;
        session.ghostUnder.assign(field.data() + slot, text.size());
        WriteRow(rows[row], haunted, row);
        reinterpret_cast<void (__cdecl*)(bool)>(kTileUpdateAll)(true);
        RefreshEntry(menu);
        return true;
    }
    session.ghostDue = now + 500;  // No room right now: look again shortly.
    return false;
}

} // namespace sth
