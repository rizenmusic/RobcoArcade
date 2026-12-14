#pragma once

#include "ArcadeLayout.h"
#include "Arcade.h"
#include "HintRules.h"

namespace sth {

enum class Show { None, Matrix, Pong, Decrypt, SectorZero, Lucky21, FeralHorde, Helios, Bankshot };

inline constexpr Show ArcadeShow(hints::TokenKind token)
{
    switch (token) {
    case hints::TokenKind::Pong: return Show::Pong;
    case hints::TokenKind::Decrypt: return Show::Decrypt;
    case hints::TokenKind::SectorZero: return Show::SectorZero;
    case hints::TokenKind::Lucky21: return Show::Lucky21;
    case hints::TokenKind::FeralHorde: return Show::FeralHorde;
    case hints::TokenKind::Helios: return Show::Helios;
    case hints::TokenKind::Bankshot: return Show::Bankshot;
    default: return Show::None;
    }
}

// Both launch paths refer to the same game on the board. Only Play claims
// its slot. A direct invitation can also exist on a board with no room.
inline std::size_t ClaimArcadeToken(Show show, const std::vector<hints::Token>& tokens, hints::Positions& used)
{
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        const auto& token = tokens[i];
        if (hints::IsArcadeToken(token.kind) && ArcadeShow(token.kind) == show && !used[token.start]) {
            used.set(token.start);
            return i;
        }
    }
    return tokens.size();
}

inline constexpr const char* ArcadeTitle(Show show)
{
    switch (show) {
    case Show::Pong: return "PONG";
    case Show::Decrypt: return "DECRYPT";
    case Show::SectorZero: return "SECTOR ZERO";
    case Show::Lucky21: return "LUCKY 21";
    case Show::FeralHorde: return "FERAL HORDE";
    case Show::Helios: return "HELIOS CIRCUIT";
    case Show::Bankshot: return "V.A.T.S. BANKSHOT";
    default: return "";
    }
}

constexpr bool IsArcade(Show show) { return show != Show::None && show != Show::Matrix; }
constexpr bool FreeCursor(Show show) { return show == Show::Lucky21 || show == Show::Helios; }
constexpr bool BlockPower(Show show, bool inMenu) { return IsArcade(show) && !inMenu && !FreeCursor(show); }

inline bool DirectPlay(bool enabled, bool direct, int forced, const hints::ArcadeWeights& weights)
{
    return enabled && direct && (forced || hints::AnyArcadeWeight(weights));
}

namespace controls {

// Absolute terminal coordinates, in the same design space as the game views.
constexpr arcade::Point outside{-10000, -10000};
inline arcade::Point Local(arcade::Point cursor, arcade::Point origin, float width, float height)
{
    return {(cursor.x - origin.x) * 665.f / width, (cursor.y - origin.y) * 476.f / height};
}

inline int CardAt(arcade::Point p, bool full = false)
{
    for (int i = 0; i < 3; ++i)
        if (arcade::CardButton(i, full).Contains(p)) return i;
    return -1;
}

inline arcade::Point Stick(int x, int y, float dead)
{
    const float len = std::hypot(float(x), float(y));
    if (len <= dead) return {};
    const float scale = (std::min)(1.f, (len - dead) / (32767.f - dead)) / len;
    return {x * scale, -y * scale};
}

// Keep the last direction when the stick centres. Shorten the ray near a wall
// instead of clamping the axes independently and changing its angle.
inline arcade::Point Aim(arcade::Point pos, arcade::Point& dir, arcade::Point stick, arcade::Bounds bounds)
{
    const float len = std::hypot(stick.x, stick.y);
    if (len > .01f) dir = {stick.x / len, stick.y / len};
    float distance = 100.f;
    const auto limit = [&](float x, float dx, float low, float high) {
        if (dx != 0) distance = (std::min)(distance, ((dx > 0 ? high : low) - x) / dx);
    };
    limit(pos.x, dir.x, bounds.left, bounds.right);
    limit(pos.y, dir.y, bounds.top, bounds.bottom);
    return {pos.x + dir.x * distance, pos.y + dir.y * distance};
}

enum Key : unsigned {
    Pause = 1, Cancel = 2, Up = 4, Down = 8, Left = 16, Right = 32, Accept = 64,
    Mouse = 128, First = 256, Second = 512, Third = 1024, Fourth = 2048,
    Dash = 4096, PerkLeft = 8192, PerkRight = 16384
};
enum class Screen { Playing, Intro, Paused };
enum class Result { Play, Wait, Menu, Start, Resume, Words, Exit };

// Drawing and hit testing use the same dimensions, including the end caps.
struct Buttons {
    float first, spacing, height;
    constexpr float Y(int i) const { return first + i * spacing; }
};
constexpr Buttons pauseButtons{152, 91, 64}, introButtons{271, 64, 50}, fullIntroButtons{263, 59, 47};
inline int ButtonAt(arcade::Point p, Buttons layout)
{
    for (int i = 0; i < 3; ++i)
        if (std::abs(p.x - 332.5f) <= 205 && std::abs(p.y - layout.Y(i)) <= layout.height / 2) return i;
    return -1;
}

struct Input {
    Screen screen = Screen::Playing;
    bool ready = false, returning = false;
    unsigned previous = 0, pressed = 0;
    bool mouseMoved = false;
    int choice = 0, mouseDown = -1;
    arcade::Point last = outside;
    arcade::Point move{}, direction{1, 0};

    bool InMenu() const { return screen != Screen::Playing; }

    Result Poll(bool active, unsigned keys, arcade::Point cursor, bool titleClick, Buttons introLayout = introButtons)
    {
        pressed = ready && active ? keys & ~previous : 0;
        const bool released = ready && active && (previous & Mouse) && !(keys & Mouse);
        mouseMoved = last.x != cursor.x || last.y != cursor.y;
        last = cursor;
        previous = keys;
        if (!active || !ready) {
            ready = active;
            mouseDown = -1;
            return Result::Wait;
        }
        // A release can reach DoClick later in this frame. Keep the game
        // covering the password grid until that event has been consumed.
        if (returning) {
            if ((keys & Mouse) || released) return Result::Menu;
            returning = false;
            screen = Screen::Playing;
            return Result::Words;
        }
        if (!InMenu()) {
            if (!(pressed & Pause) && !(titleClick && (pressed & Mouse))) return Result::Play;
            screen = Screen::Paused;
            choice = 0;
            mouseDown = -1;
            return Result::Menu;
        }
        const bool intro = screen == Screen::Intro;
        const int over = ButtonAt(cursor, intro ? introLayout : pauseButtons);
        if (mouseMoved && over >= 0) choice = over;
        if (pressed & Up) choice = (choice + 2) % 3;
        if (pressed & Down) choice = (choice + 1) % 3;
        if (pressed & Mouse) mouseDown = over;
        const bool clicked = released && over >= 0 && mouseDown == over;
        if (released) mouseDown = -1;
        if (pressed & Cancel) choice = intro ? 1 : 0;
        else if (!intro && (pressed & Pause)) choice = 0;
        else if (clicked) choice = over;
        else if (!(pressed & Accept) || (keys & Mouse)) return Result::Menu;
        if (choice == 1 && (released || (keys & Mouse))) {
            returning = true;
            return Result::Menu;
        }
        screen = Screen::Playing;
        ready = false;
        if (choice == 0) return intro ? Result::Start : Result::Resume;
        return choice == 1 ? Result::Words : Result::Exit;
    }
};

inline void DrawButtons(arcade::Painter& paint, float width, float height, Buttons layout, int choice,
                        const std::string& first, const std::array<std::string, 5>& text)
{
    const float x = width / 2, sx = width / 665.f, sy = height / 476.f;
    for (int i = 0; i < 3; ++i) {
        const float y = layout.Y(i) * sy;
        const bool selected = i == choice;
        paint.AddBox({true, x, y, 398*sx, layout.height*sy, 1, selected ? -.63f : -.87f});
        paint.AddBox({true, x-202*sx, y, 6*sx, layout.height*sy, 1, selected ? .35f : -.55f});
        paint.AddBox({true, x+202*sx, y, 6*sx, layout.height*sy, 1, selected ? .35f : -.55f});
        paint.AddFront({true, x, y, selected ? 1.f : .76f, selected ? .5f : 0.f, i == 0 ? first : text[i+1]});
    }
}

inline arcade::Frame MenuFrame(float width, float height, int choice, const std::array<std::string, 5>& text)
{
    arcade::Frame frame;
    arcade::Painter paint{frame};
    const float x = width / 2, sy = height / 476.f;
    paint.AddFront({true, x, 57 * sy, 1, .25f, text[0]});
    DrawButtons(paint, width, height, pauseButtons, choice, text[1], text);
    if (choice == 1) paint.AddFront({true, x, 420*sy, 1, 0, text[4], 0xFFBE60});
    return frame;
}
} // namespace controls
} // namespace sth
