#include "Runtime.h"

namespace sth {

DoClickFunction stockDoClick = nullptr;
DoIdleFunction stockDoIdle = nullptr;
using TerminalDraw = void (__thiscall*)(void*, void*, unsigned, void*);
TerminalDraw stockTerminalDraw = nullptr;
using TerminalPick = bool (__thiscall*)(void*, bool, float*, float*);
using PadEvent = bool (__thiscall*)(Menu*, int, float);
TerminalPick stockPick = nullptr;
PadEvent stockPadDown = nullptr, stockPadUp = nullptr;

// Pick uses the release flag only for the physical switch, before picking the
// display. Keep normal UV picking and only mask releases on our own terminal.
bool __fastcall OnTerminalPick(void* terminal, void*, bool released, float* x, float* y)
{
    const auto menu = *reinterpret_cast<const Menu* const*>(kHackingMenu);
    const auto& game = session.takeover;
    if (released && menu && menu == session.menu && BlockPower(game.show, game.input.InMenu()) &&
        Read<const Tile*>(terminal, kRenderedMenuTile) == Read<const Tile*>(menu, kMenuRoot))
        released = false;
    return stockPick(terminal, released, x, y);
}

// Only games using the stock glyph as their aim need navigation underneath.
bool __fastcall OnPadDown(Menu* menu, void*, int button, float value)
{
    const auto& game = session.takeover;
    if (session.menu == menu && IsArcade(game.show)) {
        if (button == 6 || button == 9) return true;  // Back and A are sampled in PollInput.
        if (button >= 1 && button <= 4 &&
            (game.input.InMenu() || FreeCursor(game.show) || game.show == Show::FeralHorde)) return true;
    }
    return stockPadDown(menu, button, value);
}

bool __fastcall OnPadUp(Menu* menu, void*, int button, float value)
{
    auto& game = session.takeover;
    if (button == 10 && session.menu == menu && IsArcade(game.show) && game.input.InMenu()) {
        game.cancelOnB = true;
        return true;
    }
    return stockPadUp(menu, button, value);
}

void ExitTerminal(Menu* menu)
{
    // Same path as B release, with the native fade and cooldown. Keep earlier hooks.
    stockPadUp(menu, 10, 1.f);
}

// Tile::UpdateTile may postpone CHANGE_TEXTURE while the parent menu is culled.
// FORenderedMenu::Draw unculls that root even then. With no spTileTexture,
// TileShader::SetupGeometryTextures leaves stage 0 on the previous UI texture.
// Omit only that unready quad for this pass. Keeping the XML visible lets
// the normal tile update wake it and load the background on subsequent frames.
void* PendingTerminalBackground(const Tile* root)
{
    auto* background = FindChild(root, "hacking_background");
    if (!background)
        background = FindChild(FindChild(root, "computers_depth_rect"), "computers_background");
    if (!background || Read<std::uintptr_t>(background, 0) != kTileImageVtable) return nullptr;
    const auto property = Read<const void*>(background, kImageShaderProperty);
    if (!property || Read<std::uintptr_t>(property, 0) != kTileShaderPropertyVtable ||
        Read<const void*>(property, kShaderTileTexture)) return nullptr;
    return Read<void*>(background, kTileModel);
}

void __fastcall OnTerminalDraw(void* terminal, void*, void* target, unsigned clear, void* swap)
{
    auto* model = PendingTerminalBackground(Read<const Tile*>(terminal, kRenderedMenuTile));
    const bool hide = model && !(Read<unsigned>(model, kNiObjectFlags) & kAppCulled);
    if (hide) Write(model, kNiObjectFlags, Read<unsigned>(model, kNiObjectFlags) | kAppCulled);
    stockTerminalDraw(terminal, target, clear, swap);
    if (hide) Write(model, kNiObjectFlags, Read<unsigned>(model, kNiObjectFlags) & ~kAppCulled);
}

void __fastcall OnDoClick(Menu* menu, void*, int id, Tile* target)
{
    if (planting.menu == menu && planting.gridHidden) return;
    // A whole-screen show owns the field: its glyphs are no words and no brackets. A click on the
    // Matrix washes the rain away at once; interactive games use pad confirmation, never a password guess.
    if (session.menu == menu && session.takeover.show != Show::None) {
        auto& takeover = session.takeover;
        if (takeover.show == Show::Matrix) hints::QuitMatrix(takeover.matrix, GetTickCount() - takeover.start);
        return;
    }
    Tile* resolved = target;
    reinterpret_cast<void* (__cdecl*)()>(kInterfaceInstance)();
    if (reinterpret_cast<bool (__cdecl*)()>(kHas360Controller)()) {
        resolved = Read<Tile*>(menu, kOverTileOffset);
    }
    if (!resolved && id >= 0 && id < 8) {
        resolved = Read<Tile*>(menu, kPasswordRectOffset - 2 * sizeof(void*) + id * sizeof(void*));
    }
    const auto stageBefore = Read<unsigned>(menu, kStageOffset);
    const auto attemptsBefore = Read<unsigned>(menu, kAttemptsOffset);
    const auto wordsBefore = Read<unsigned>(menu, kWordsRemainingOffset);
    if (session.menu == menu && session.ghostEnd) {
        // The ghost's letters must never reach the stock click as a guess: it goes first, and a
        // click on its own row only clears the entry.
        const auto ghostRow = session.ghostSlot / hints::kCharsPerRow;
        const auto cursor = CursorOn(menu);
        Unhaunt(menu, false);
        if (cursor.over && cursor.row == ghostRow) {
            CallThis<void>(kClearEntry, menu);
            return;
        }
    }
    const bool token = HandleTokenClick(menu, id, resolved);
    if (!token) stockDoClick(menu, id, target);
    if (session.menu != menu || stageBefore != kStageInGame) return;
    const auto stageAfter = Read<unsigned>(menu, kStageOffset);
    if (!token || stageAfter == kStageFinished) Quip(menu, attemptsBefore, stageAfter);
    if (stageAfter == kStageInGame) EyesReact(menu, attemptsBefore, wordsBefore);

    // Without a token the stock click took a word: only that pays the risk bonus.
    if (stageAfter == kStageFinished) PayBonus(menu, !token);
}

// The click that cracked the terminal: the stock code has just paid the hacking reward
// (ExperiencePoints for ACTIVITY_HACK_COMPUTER at the terminal's lock level); the bonuses
// collected on this field add their share of it once more, up to the cap. The risk bonus counts
// only when the player guessed the word: an arcade win or a smiley typing it forfeits it.
void PayBonus(Menu* menu, bool guessedWord)
{
    const float bonus = session.bonusXp + (guessedWord ? session.riskXp : 0.0f);
    session.bonusXp = session.riskXp = 0.0f;
    if (bonus > 0.0f) {
        const auto terminal = Read<const void*>(menu, kTerminalOffset);
        const auto reference = Read<const void*>(menu, kTerminalRefOffset);
        if (terminal && reference) {
            const int level = LockLevel(menu);
            using Points = int (__cdecl*)(int, int);
            const int base = reinterpret_cast<Points>(kGetExperiencePoints)(kActivityHackComputer, level);
            RewardExperience(hints::BonusXp(base, bonus, config.maxBonusXp));
        }
    }
}

// The stock DoIdle shows the word under the cursor: a floating copy over the field and the
// entry typed into the log, both taken from the word list, not from the tiles. While a show runs
// it must show nothing, so the entry is suppressed right before the stock call (it clears the
// entry and drops the flag when the cursor is off a word) and wiped after it if it still shows.
void __fastcall OnDoIdle(Menu* menu, void*)
{
    // Use the two stock skip actions, including the native re-entry cooldown.
    // The attempts row can need an extra idle pass even after ForceFinish.
    // Hide only the row text until Update can hand it to the game.
    if (Read<unsigned>(menu, kStageOffset) <= kStagePregame &&
        Read<unsigned>(menu, kFadeStateOffset) == kFadeShown && HackingOnTop() &&
        *reinterpret_cast<Menu* const*>(kHackingMenu) == menu) {
        PrepareBoard(menu);
        if (planting.direct != hints::TokenKind::Count) {
            if (Read<unsigned>(menu, kStageOffset) == kStageIntro) stockDoClick(menu, -1, nullptr);
            if (!planting.gridHidden && Read<unsigned>(menu, kStageOffset) == kStagePregame) {
                if (!planting.tried) PlantTokens(menu);
                stockDoClick(menu, -1, nullptr);
                ShowGrid(menu, false);
                planting.gridHidden = true;
            }
        }
    }
    // Once the terminal is opening there is no hover, and stockDoIdle can
    // hand the display to ComputersMenu. Do not touch the old tiles afterwards.
    const bool show = ((planting.menu == menu && planting.gridHidden) ||
                       (session.menu == menu && session.takeover.show != Show::None)) &&
                      Read<unsigned>(menu, kStageOffset) == kStageInGame;
    if (show) Write(menu, kSuppressEntryOffset, true);
    stockDoIdle(menu);
    if (!show) return;
    const auto field = Read<const Tile*>(menu, kPasswordRectOffset);
    const bool floating = field && (GetFloat(field, kUser1) >= 0.0f || GetFloat(field, kUser4) >= 0.0f);
    const auto entry = Read<const char*>(menu, kEntryTextOffset);
    if (floating || (entry && *entry)) CallThis<void>(kClearEntry, menu);
    Write(menu, kSuppressEntryOffset, true);
    if (session.menu == menu && session.takeover.tiles.fullscreen) {
        if (const auto cursor = Read<Tile*>(menu, kCursorRectOffset)) {
            if (GetFloat(cursor, kVisible) != 0.0f) SetFloat(cursor, kVisible, 0.0f);
        }
    }
}

// Replaces a slot of the HackingMenu vtable, chaining to whatever is there: the stock function,
// or a hook another plugin put there earlier.
template <class Function>
bool HookSlot(std::uintptr_t slotAddress, std::uintptr_t stock, const void* hook, Function& original)
{
    const auto slot = reinterpret_cast<std::uintptr_t*>(slotAddress);
    const auto current = *slot;
    if (!current || (InImage(reinterpret_cast<const void*>(current)) && current != stock)) return false;
    DWORD protection = 0;
    if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &protection)) return false;
    original = reinterpret_cast<Function>(current);
    *slot = reinterpret_cast<std::uintptr_t>(hook);
    VirtualProtect(slot, sizeof(*slot), protection, &protection);
    return true;
}

// Shows need both: without the DoIdle hook the stock word would show through them, so they
// never start (see Update).
void InstallClickHook()
{
    HookSlot(kTerminalDrawSlot, kStockTerminalDraw, reinterpret_cast<const void*>(&OnTerminalDraw), stockTerminalDraw);
    if (!HookSlot(kDoClickSlot, kStockDoClick, reinterpret_cast<const void*>(&OnDoClick), stockDoClick)) return;
    if (!HookSlot(kTerminalPickSlot, kStockTerminalPick, reinterpret_cast<const void*>(&OnTerminalPick), stockPick)) return;
    HookSlot(kPadDownSlot, kStockPadDown, reinterpret_cast<const void*>(&OnPadDown), stockPadDown);
    if (!HookSlot(kPadUpSlot, kStockPadUp, reinterpret_cast<const void*>(&OnPadUp), stockPadUp)) return;
    HookSlot(kDoIdleSlot, kStockDoIdle, reinterpret_cast<const void*>(&OnDoIdle), stockDoIdle);
}

} // namespace sth
