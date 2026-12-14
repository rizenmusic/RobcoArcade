#include "Runtime.h"

#include <chrono>
#include <Xinput.h>

namespace sth {

unsigned ArcadeTick()
{
    using namespace std::chrono;
    return static_cast<unsigned>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

bool GameFocused()
{
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

// Only restore a cursor that still belongs to this manager.
void HideCursor(bool hide)
{
    static Tile* saved = nullptr;
    static float alpha = 0;
    const auto manager = *reinterpret_cast<const void* const*>(kHackingInterface);
    const auto tile = manager ? Read<Tile*>(manager, kCursorTileOffset) : nullptr;
    if (tile != saved) saved = nullptr;
    if (hide && tile && !saved) {
        saved = tile;
        alpha = GetFloat(tile, kAlpha);
        SetFloat(tile, kAlpha, 0.0f);
    } else if (!hide && saved) {
        SetFloat(saved, kAlpha, alpha);
        saved = nullptr;
    }
}

bool UsingPad()
{
    const auto manager = *reinterpret_cast<const void* const*>(kHackingInterface);
    return manager && reinterpret_cast<bool (__cdecl*)()>(kHas360Controller)() &&
           !Read<bool>(manager, kShowMouseOffset);
}

void BeginInput(Takeover& game, arcade::Point centre, arcade::Bounds bounds, float height)
{
    game.input = {};
    game.cancelOnB = false;
    game.arcadePad = UsingPad();
    game.pointer = {};
    game.pointer.aim = arcade::Clamp(centre, bounds);
    game.bounds = bounds;
    const float sensitivity = game.show == Show::SectorZero ? config.sectorMouseSensitivity : config.mouseSensitivity;
    game.gain = sensitivity * height / 480.0f;
    game.clock = {ArcadeTick(), game.start, false};
}

// The rendered pick is in back-buffer pixels on a 4:3 surface. Both axes
// scale by 960/height (GetPipboyMouseX also applies the aspect correction).
// Outside that surface the engine retains the last successful coordinates.
static arcade::Point TileOrigin(const Tile* tile)
{
    return {CallThis<float>(kTileRealX, tile), CallThis<float>(kTileRealY, tile)};
}

static arcade::Point ScreenPoint(const void* manager)
{
    if (!Read<bool>(manager, kOverRendered)) return controls::outside;
    const float h = reinterpret_cast<float (__cdecl*)()>(kRealHeight)();
    if (!(h > 0)) return controls::outside;
    return {Read<float>(manager, kRenderedX) * 960 / h, Read<float>(manager, kRenderedY) * 960 / h};
}

static bool PauseHint(const Takeover& game, arcade::Point screen)
{
    if (game.tiles.fullscreen && FreeCursor(game.show)) {
        const auto origin = TileOrigin(game.tiles.root);
        return arcade::pauseHint.Contains(arcade::Terminal(game.width, game.height).Local(
            {screen.x - origin.x, screen.y - origin.y}));
    }
    const auto title = game.tiles.title;
    if (!title || !FreeCursor(game.show)) return false;
    const auto origin = TileOrigin(title);
    const float right = origin.x + GetFloat(title, kWidth);
    return screen.x >= right - 17.f * config.pauseKeyText.size() && screen.x <= right &&
           screen.y >= origin.y && screen.y < origin.y + GetFloat(title, kHeight);
}

static bool Held(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

static unsigned Keys(const XINPUT_GAMEPAD& pad)
{
    using namespace controls;
    unsigned keys = 0;
    const auto b = pad.wButtons;
    if (Held('P') || (b & XINPUT_GAMEPAD_BACK)) keys |= Pause;
    if (Held(VK_UP) || (b & XINPUT_GAMEPAD_DPAD_UP) || pad.sThumbLY > 16000) keys |= Up;
    if (Held(VK_DOWN) || (b & XINPUT_GAMEPAD_DPAD_DOWN) || pad.sThumbLY < -16000) keys |= Down;
    if (Held(VK_LEFT) || (b & XINPUT_GAMEPAD_DPAD_LEFT) || pad.sThumbLX < -16000) keys |= Left;
    if (Held(VK_RIGHT) || (b & XINPUT_GAMEPAD_DPAD_RIGHT) || pad.sThumbLX > 16000) keys |= Right;
    if (Held(VK_RETURN) || Held(VK_SPACE) || (b & XINPUT_GAMEPAD_A)) keys |= Accept;
    if (Held(VK_LBUTTON)) keys |= Mouse;
    if (Held(VK_SPACE) || Held(VK_RBUTTON) || Held(VK_LSHIFT) ||
        (b & (XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_LEFT_SHOULDER | XINPUT_GAMEPAD_RIGHT_SHOULDER))) {
        keys |= Dash;
    }
    if ((keys & Left) || (b & XINPUT_GAMEPAD_LEFT_SHOULDER)) keys |= PerkLeft;
    if ((keys & Right) || (b & XINPUT_GAMEPAD_RIGHT_SHOULDER)) keys |= PerkRight;
    for (int i = 0; i < 4; ++i)
        if (Held('1' + i) || Held(VK_NUMPAD1 + i)) keys |= First << i;
    return keys;
}

static void MoveHorde(Takeover& game, const XINPUT_GAMEPAD& pad)
{
    using namespace controls;
    auto& input = game.input;
    const auto b = pad.wButtons;
    input.move = Stick(pad.sThumbLX, pad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    if (Held('A') || Held(VK_LEFT) || (b & XINPUT_GAMEPAD_DPAD_LEFT)) input.move.x -= 1;
    if (Held('D') || Held(VK_RIGHT) || (b & XINPUT_GAMEPAD_DPAD_RIGHT)) input.move.x += 1;
    if (Held('W') || Held(VK_UP) || (b & XINPUT_GAMEPAD_DPAD_UP)) input.move.y -= 1;
    if (Held('S') || Held(VK_DOWN) || (b & XINPUT_GAMEPAD_DPAD_DOWN)) input.move.y += 1;
    if (!game.arcadePad) return;
    const auto stick = Stick(pad.sThumbRX, pad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    const auto aim = Aim(game.feralHorde.player, input.direction, stick,
                         {8, horde::kHudY + 8, horde::kWidth - 8, horde::kHeight - 8});
    game.pointer.aim = {aim.x * game.width / horde::kWidth, aim.y * game.height / horde::kHeight};
}

static void SelectCell(Takeover& game, arcade::Point local)
{
    using namespace controls;
    auto& g = game.heliosGame;
    const unsigned keys = game.input.pressed;
    if (game.arcadePad) {
        const int cell = g.selected >= 0 ? g.selected : g.inlet;
        const int dx = int(bool(keys & Right)) - int(bool(keys & Left));
        const int dy = int(bool(keys & Down)) - int(bool(keys & Up));
        const int x = std::clamp(cell % g.n + dx, 0, g.n - 1);
        const int y = std::clamp(cell / g.n + dy, 0, g.n - 1);
        local = g.Centre(y * g.n + x);
    }
    game.pointer.aim = local;
}

controls::Result PollInput(Menu* menu, Takeover& game)
{
    using namespace controls;
    const auto manager = *reinterpret_cast<const void* const*>(kHackingInterface);
    const bool active = manager && GameFocused() && HackingOnTop();
    game.arcadePad = active && UsingPad();
    const auto pad = game.arcadePad ? Read<XINPUT_GAMEPAD>(reinterpret_cast<const void*>(kCurrentPad), 0)
                                    : XINPUT_GAMEPAD{};
    const auto screen = active && !game.arcadePad && (FreeCursor(game.show) || game.input.InMenu())
                        ? ScreenPoint(manager) : outside;
    auto local = outside;
    if (screen.x != outside.x) {
        const auto origin = TileOrigin(game.tiles.root);
        const arcade::Point point{screen.x - origin.x, screen.y - origin.y};
        if (!game.input.InMenu() && game.show == Show::Helios)
            local = helios::BoardLayout(game.width, game.height, game.tiles.fullscreen).Local(point);
        else if (!game.input.InMenu() && game.show == Show::Lucky21 && game.tiles.fullscreen)
            local = arcade::Terminal(game.width, game.height).Local(point);
        else
            local = Local(screen, origin, game.width, game.height);
    }
    unsigned keys = active && !game.winSubmitted ? Keys(pad) : 0;
    if (game.cancelOnB) keys |= Cancel;
    game.cancelOnB = false;
    const bool intro = game.input.screen == Screen::Intro;
    const auto buttons = game.tiles.fullscreen && FreeCursor(game.show) ? fullIntroButtons : introButtons;
    const auto result = game.input.Poll(active, keys, local, !intro && (keys & Mouse) && PauseHint(game, screen), buttons);
    HideCursor(active && !game.arcadePad && BlockPower(game.show, game.input.InMenu()));
    if (intro) return result; // No round clock or pointer until StartRound calls BeginInput.
    const bool play = game.clock.Advance(ArcadeTick(), active && !game.input.InMenu());
    auto& pointer = game.pointer;
    if (result != Result::Play || !play) {
        pointer.baseline = false;
        if (game.show == Show::SectorZero) game.sectorZero.mouseLead = 0;
        game.glyph = game.arcadePad ? CursorOn(menu) : hints::Cursor{};
        if (!active || game.input.InMenu()) StopLoopSound(game.hordeLoop);
        return result == Result::Play ? Result::Wait : result;
    }
    if (game.show == Show::FeralHorde) MoveHorde(game, pad);
    if (FreeCursor(game.show)) {
        if (game.show == Show::Helios) SelectCell(game, local);
        return result;
    }
    if (game.arcadePad) {
        pointer.mouse = pointer.baseline = false;
        if (game.show == Show::FeralHorde) return result;
        const auto at = CursorOn(menu);
        if (at.over && (!game.glyph.over || at.row != game.glyph.row || at.glyph != game.glyph.glyph)) {
            const bool arena = game.show == Show::SectorZero || game.show == Show::Pong || game.show == Show::Decrypt;
            if (game.show == Show::Bankshot || (arena && game.tiles.fullscreen)) {
                const auto col = at.row / hints::kRowsPerColumn * hints::kCharsPerRow +
                                 (std::max)(at.glyph, hints::kAddressPrefix) - hints::kAddressPrefix;
                const float u = (col + .5f) / (2 * hints::kCharsPerRow);
                const float v = (at.row % hints::kRowsPerColumn + .5f) / hints::kRowsPerColumn;
                const auto& b = game.bounds;
                pointer.aim = {b.left + u * (b.right-b.left), b.top + v * (b.bottom-b.top)};
            } else {
                const float x = game.lineX[at.row] + (static_cast<float>(at.glyph) + 0.5f) * game.glyphWidth;
                pointer.aim = arcade::Clamp({x, game.lineY[at.row]}, game.bounds);
            }
        }
        game.glyph = at;
    } else {
        game.glyph = {};
        const bool zero = game.show == Show::SectorZero;
        const bool raw = zero ? config.sectorRawMouse : config.rawMouse;
        const auto axes = raw ? *reinterpret_cast<const void* const*>(kInputGlobals) : nullptr;
        if (zero) {
            float dx = 0;
            if (raw) {
                pointer.baseline = false;
                if (axes) dx = static_cast<float>(Read<int>(axes, kMouseDeltaX));
            } else {
                dx = pointer.ScreenDelta({Read<float>(manager, kCursorPosOffset), 0}).x;
            }
            game.sectorMouseDx = dx * game.gain * sector::kWidth / game.width;
        } else if (axes) {
            pointer.baseline = false;
            pointer.Move({static_cast<float>(Read<int>(axes, kMouseDeltaX)),
                          static_cast<float>(Read<int>(axes, kMouseDeltaY))}, game.gain, game.bounds);
        } else {
            pointer.Screen({Read<float>(manager, kCursorPosOffset), -Read<float>(manager, kCursorPosOffset + 8)},
                           game.gain, game.bounds);
        }
    }
    return result;
}

lucky21::Action PollCards(Takeover& game)
{
    using namespace controls;
    const unsigned pressed = game.input.pressed;
    int& selected = game.lucky.selected;
    const int over = CardAt(game.input.last, game.tiles.fullscreen);
    if (over >= 0 && (game.input.mouseMoved || (pressed & Mouse))) selected = over;
    if (pressed & Left) selected = (selected + 2) % 3;
    if (pressed & Right) selected = (selected + 1) % 3;
    for (int i = 0; i < 3; ++i) {
        if (pressed & (First << i)) {
            selected = i;
            return static_cast<lucky21::Action>(i);
        }
    }
    if (pressed & Mouse) return over >= 0 ? static_cast<lucky21::Action>(over) : lucky21::Action::None;
    return pressed & Accept ? static_cast<lucky21::Action>(selected) : lucky21::Action::None;
}

} // namespace sth
