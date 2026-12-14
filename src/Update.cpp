#include "Runtime.h"

namespace sth {

Session session;

void Update()
{
    const auto menu = *reinterpret_cast<const Menu* const*>(kHackingMenu);
    if (session.menu != menu) {
        StopLoopSound(session.takeover.hordeLoop);
        HideCursor(false);
        session = {};
        session.menu = menu;
    }
    if (planting.menu != menu) planting = {menu};
    if (layer.menu != menu) layer = {menu};
    if (!menu) return;

    const auto stage = Read<unsigned>(menu, kStageOffset);
    // Leave the victory layer in place until the engine swaps the rendered menu.
    // EndTakeover would reveal the password grid, including on the fade-out frame.
    if (stage == kStageFinished && session.takeover.winSubmitted) {
        if (Read<unsigned>(menu, kFadeStateOffset) == kFadeShown)
            RunTakeover(const_cast<Menu*>(menu));
        else HideCursor(false);
        return;
    }
    if (stage < kStageInGame && session.takeover.winSubmitted) {
        // A new menu can reuse the old address without an intervening null frame.
        HideCursor(false);
        session = {};
        session.menu = menu;
        planting = {menu};
        layer = {menu};
    }
    if (stage == kStageIntro) PrepareBoard(menu);
    if (stage == kStagePregame && !planting.tried) PlantTokens(menu);
    if (stage != kStageInGame || Read<unsigned>(menu, kFadeStateOffset) != kFadeShown) {
        EndTakeover(const_cast<Menu*>(menu));
        if (session.firstRow) Unhaunt(const_cast<Menu*>(menu));
        RestoreRows(menu);
        if (stage < kStageInGame && session.firstRow) {
            session = {};
            session.menu = menu;
        }
        return;
    }

    // Hand visibility to ShowLayer this frame. Restore first so an unreadable
    // board, missing XML tiles or a failed launch always leaves normal hacking.
    if (planting.gridHidden) {
        planting.gridHidden = false;
        ShowGrid(menu, true);
        Write(const_cast<Menu*>(menu), kSuppressEntryOffset, false);
        RefreshEntry(const_cast<Menu*>(menu));
    }

    // A show draws over the field, addresses too, so the board cannot be read while it runs.
    if (session.takeover.show != Show::None && RunTakeover(const_cast<Menu*>(menu))) return;

    std::array<Tile*, hints::kRows> rows{};
    hints::Board board{};
    if (!ReadBoard(menu, rows, board)) return;

    const auto used = UsedBonuses(menu);
    if (session.firstRow != rows.front()) {
        session = {};
        session.menu = menu;
        session.firstRow = rows.front();
        session.originalBoard = hints::CopyBoard(board);
        if (planting.tried && planting.firstLine == Read<const void*>(menu, kFirstGridLineOffset)) {
            session.tokens = planting.tokens;
            session.bugUnder = planting.bugUnder;
            session.faces.assign(session.tokens.size(), {});
        }
        PrepareBoard(menu);
        session.anomaly = planting.anomaly;
        if (!session.tokens.empty() || planting.direct != hints::TokenKind::Count)
            session.password = ReadPassword(menu, session.originalBoard);
        if (planting.direct != hints::TokenKind::Count && !session.password.empty()) {
            // Auto-open only once. A later preview uses the token on this board.
            session.arcadeDue = ArcadeShow(planting.direct);
            planting.direct = hints::TokenKind::Count;
        }
        if (session.anomaly == hints::Anomaly::Ghost) {
            session.ghostDue = GetTickCount() + 2500 + static_cast<DWORD>(Random(3001));
        }
        // The Matrix comes at a random moment of the hack.
        if (session.anomaly == hints::Anomaly::Matrix && stockDoClick) {
            session.matrixDue = GetTickCount() + 4000 + static_cast<DWORD>(Random(14001));
        }
        // Science marks a share of the pairs this field starts with.
        const auto stockPairs = hints::FindHints(board, used | hints::TokenOpenings(session.tokens), hints::kSlots).count();
        session.limit = config.scienceBrackets ? hints::HintCount(ActorValue(kScienceActorValue), stockPairs) : 0;
        session.initialHints = hints::FindHints(board, used | hints::TokenOpenings(session.tokens),
                                                session.limit);
        SetEyesMoods(menu);
        session.attempts = Read<unsigned>(menu, kAttemptsOffset);
        session.logTail = Read<const LogNode*>(menu, kLogTailOffset);
    }

    ObserveGuesses(menu);
    PurgePeek(menu);

    const auto writableMenu = const_cast<Menu*>(menu);
    if (session.arcadeDue != Show::None) {
        const auto show = session.arcadeDue;
        session.arcadeDue = Show::None;
        if (StartTakeover(writableMenu, show)) {
            RunTakeover(writableMenu);
            return;
        }
    }
    if (session.matrixDue && static_cast<LONG>(GetTickCount() - session.matrixDue) >= 0 &&
        Read<unsigned>(menu, kWordsRemainingOffset) > 1) {
        session.matrixDue = 0;
        if (StartTakeover(writableMenu, Show::Matrix)) {
            RunTakeover(writableMenu);
            return;
        }
    }

    // With one word left a bracket only answers "Entry denied", so bonuses are no longer marked.
    const bool bonusesWork = Read<unsigned>(menu, kWordsRemainingOffset) > 1;
    // Risky exploits sleep (look and act like plain brackets) while they cannot be used.
    hints::Positions asleep;
    for (const auto& token : session.tokens) {
        if (hints::IsRisky(token.kind) && !RiskArmed(menu)) asleep.set(token.start);
    }
    // A frame change rewrites its row's text, so the board is read again.
    const auto cursor = CursorOn(menu);
    const auto writable = const_cast<Menu*>(menu);
    const bool haunted = Haunt(writable, cursor);
    const bool animated = AnimateTokens(menu, bonusesWork, asleep, cursor);
    if (animated) RefreshEntry(writable);
    const bool abducted = Abduct(writable);
    if ((haunted || animated || abducted) && !ReadBoard(menu, rows, board)) return;
    const auto field = hints::CopyBoard(board);
    hints::Marks marks;
    if (session.limit && bonusesWork) {
        marks.hints = hints::FindHints(board, used | hints::TokenOpenings(session.tokens), hints::kSlots);
        if (session.limit != hints::kSlots) marks.hints &= session.initialHints;
    }
    if (config.dimRejected) marks.rejected = session.rejected;
    // The bug underground is junk; the junk it stirs wears its colour.
    for (const auto& token : session.tokens) {
        if (token.kind == hints::TokenKind::Bug && session.burrow.under) asleep.set(token.start);
    }
    if (bonusesWork) marks.tokens = hints::TokenGlyphs(session.tokens, used, asleep);
    const auto dirt = BugDirt(GetTickCount());
    for (std::size_t slot = 0; slot < hints::kSlots; ++slot) {
        if (dirt[slot] && marks.tokens[slot] == hints::Style::Normal && !hints::IsLetter(field[slot])) {
            marks.tokens[slot] = hints::Style::Dirt;
        }
    }
    if (!session.reveals.empty()) {
        marks.revealed = hints::RevealedGlyphs(field, session.password, session.reveals);
    }
    const float breath = config.breathing ? hints::Breath(GetTickCount64()) : 1.0f;
    hints::Look look{config.dimJunk ? config.junk : 1.0f, config.rejected, breath};
    look.tokens = config.tokenLook;
    look.calm = config.calmTint;
    // The UFO's lights flick on and off at an uneven beat, mostly on.
    const auto beat = static_cast<std::uint32_t>(GetTickCount() / 170) * 2654435761u;
    look.ufoLit = (beat >> 28) % 3 != 0;
    const auto cascade = session.neon ? GetTickCount() - session.cascadeStart : 0;

    const auto firstShape = RowShape(rows.front());
    const auto mode = firstShape ? ResolveColorMode(firstShape) : ColorMode::Unknown;
    if (mode == ColorMode::Unknown) return;

    for (std::size_t row = 0; row < rows.size(); ++row) {
        auto& rendered = session.rendered[row];
        const auto styles = hints::StylesForRow(board, row, marks);
        // After the UFO every row wears the new ink, so none is plain.
        bool plain = look.junk >= 1.0f && !session.neon;
        for (const auto style : styles) {
            plain = plain && (style == hints::Style::Normal || style == hints::Style::Junk);
        }
        const auto sweep = session.neon ? hints::CascadeRow(row, cascade, kCascadeMs) : hints::Sweep{false, 0.0f};
        if (!plain || rendered.colors) ColorRow(FindRowText(rows[row]), styles, rendered, mode, look, sweep);
    }
}

} // namespace sth
