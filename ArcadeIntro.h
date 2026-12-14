#pragma once

#include "ArcadeRules.h"
#include "CircuitViews.h"
#include "Decrypt.h"
#include "FeralHorde.h"

namespace sth::intro {

using circuitview::Canvas;
using circuitview::ink;
using circuitview::amber;
using circuitview::crimson;
constexpr float cx = 332.5f;
constexpr float cy = 79.f;

// Small, silent loops on the same phosphor as the game. No game state or RNG.
inline void Illustration(Canvas& v, Show show, unsigned age)
{
    const float t = float(age % 3200u) / 3200.f;
    const float wave = std::sin(2 * circuitview::pi * t);
    switch (show) {
    case Show::Pong: {
        for (int i = -3; i <= 3; ++i) v.Box(cx, cy + 10*i, 2, 5, ink, .4f);
        for (float side : {-1.f, 1.f})
            v.Box(cx + 169*side, cy + side*11, 7, 38, ink);
        for (int i = 0; i < 8; ++i) {
            const float u = t - i*.012f;
            const float x = 1 - 4*std::abs(u - std::round(u));
            v.Box(cx + 160*x, cy + 21*x, 10.f-i, 10.f-i, i ? ink : amber, 1-i*.13f);
        }
        break;
    }
    case Show::Decrypt:
        for (float side : {-1.f, 1.f}) {
            for (int i = 0; i < 5; ++i) {
                const float x = 48 + std::fmod(i*33.f + (1-t)*165, 165.f);
                v.Box(cx + side*x, cy + side*(i%3-1)*22, 22, 6, ink, .8f - .002f*x);
            }
        }
        v.DiamondFrame(cx, cy + 9*wave, 24, 2, ink, .7f, t*circuitview::pi);
        v.Text(cx, cy + 9*wave, "+", amber);
        break;
    case Show::SectorZero: {
        for (int i = -2; i <= 2; ++i) {
            const float x = cx + i*66 + 18*wave;
            v.Box(x, 56, 23, 10, ink);
            v.Box(x, 56, 7, 4, i ? ink : crimson, 1, 0, i ? -.8f : 0.f, 3.2f);
            for (float s : {-1.f, 1.f}) v.Box(x + 13*s, 60, 4, 13, ink, 1, -.5f*s);
        }
        const float x = cx + 35*wave;
        v.Line({x-16,112}, {x,90}, 4, ink);
        v.Line({x,90}, {x+16,112}, 4, ink);
        v.Box(x, 106, 8, 10, ink);
        v.Box(x, 84 - 20*std::fmod(8*t,1.f), 3, 8, amber);
        break;
    }
    case Show::Lucky21:
        for (float side : {-1.f, 1.f}) {
            const float x = cx + side*36, y = cy - 4*side*wave;
            v.RectFrame(x, y, 49, 61, 2, ink);
            v.Text(x, y, side < 0 ? "A" : "K", side < 0 ? ink : amber);
            for (float s : {-1.f, 1.f}) {
                v.Box(x + s*17, y + s*23, 5, 5, ink, .8f, .785f);
                v.DiamondFrame(cx + side*(110 + 21*s), cy, 7, 2, ink, .5f);
            }
        }
        break;
    case Show::FeralHorde:
        // A skull surrounded by the four brackets of a tracking reticle.
        v.Corners(cx, cy, 34, 12, ink, .65f);
        v.Box(cx, cy-6, 42, 31, ink);
        v.Box(cx, cy+13, 26, 13, ink);
        for (float side : {-1.f, 1.f}) {
            v.Box(cx + 10*side, cy-5, 13, 8, ink, 1, -.25f*side, -.92f, 3.2f);
            v.Box(cx + 9*side, cy-4, 5, 3, crimson, .8f+.2f*wave, 0, 0, 3.4f);
            v.Box(cx + 5*side, cy+17, 3, 8, ink, 1, 0, -.94f, 3.2f);
            for (int i = 0; i < 3; ++i) {
                const float x = cx + side*(83 + i*40 + wave*7);
                v.Line({x-12*side, cy+21}, {x+10*side, cy-21}, 6, ink, .85f-.24f*i);
            }
        }
        break;
    case Show::Helios:
        for (float side : {-1.f, 1.f}) {
            const float x = cx + side*145, y = cy + side*23;
            v.RectFrame(x, y, 18, 18, 3, ink);
            v.Line({x-side*10,y}, {cx+side*91,y}, 5, ink);
            v.Line({cx+side*91,y}, {cx+side*68,cy}, 5, ink);
            v.Line({cx+side*68,cy}, {cx+side*24,cy}, 5, ink);
            v.Box(cx+side*5, cy, 4, 18, amber);
        }
        v.DiamondFrame(cx, cy, 24, 3, amber);
        for (int i = 0; i < 4; ++i) {
            const float x = std::fmod(t*580 + i*72.5f,290.f)-145;
            if (std::abs(x) > 25)
                v.Box(cx+x, cy+std::copysign(std::clamp(std::abs(x)-68,0.f,23.f),x), 7, 7, ink, 1, 0, .85f);
        }
        break;
    case Show::Bankshot: {
        for (int i = 0; i < 3; ++i) {
            const float x = cx - 180 + i*120, dy = i == 1 ? -29.f : 29.f;
            v.Line({x,cy+dy}, {x+120,cy-dy}, 3, ink, .75f);
            v.DiamondFrame(x+60, cy, 14, 3, i == 1 ? crimson : ink);
            if (i) v.Box(x, cy+dy, 53, 4, ink);
            const float u = t*3-i;
            if (u >= 0 && u < 1) v.Box(x+120*u, cy+dy*(1-2*u), 9, 9, amber);
        }
        break;
    }
    default: break;
    }
}

inline arcade::Frame Frame(Show show, float width, float height, int choice, unsigned age, bool pad,
                           int skill, int points, const IntroText& text, const std::array<std::string,5>& pause,
                           bool full = false, bool sectorBossOnly = false)
{
    arcade::Frame frame;
    if (!IsArcade(show)) return frame;
    Canvas v(frame, width, height);
    const auto& rules = text.For(show);
    std::string goal = rules.goal, tip = rules.tip;
    if (show == Show::SectorZero && sectorBossOnly) goal = WithNumber(text.sectorBossGoal, skill + 1);
    if (show == Show::Pong) goal = WithNumber(goal, points);
    if (show == Show::FeralHorde) goal = WithNumber(goal, horde::kSkills[skill].waveCount);
    if (show == Show::Decrypt) goal = WithNumber(goal, int(decrypt::SkillFor(skill).durationMs / 1000));
    if (show == Show::Bankshot) tip = WithNumber(tip, bankshot::ShotsPerRoom(skill));
    if (show == Show::Helios && helios::kCaps[skill]) tip = WithNumber(text.caps, helios::kCaps[skill]);
    const std::string title = ArcadeTitle(show);
    const float gap = 20 + 8.5f*float(title.size());
    for (float side : {-1.f, 1.f}) {
        v.Box(cx + side*(gap+300)/2, 19, 300-gap, 2, ink, .52f);
        v.Box(cx + side*305, 19, 6, 10, ink);
    }
    v.Text(cx, 19, title, ink, 1, .45f);
    Illustration(v, show, age);
    if (show == Show::FeralHorde) {
        v.Text(cx, 138, goal, ink, 1, .22f);
        v.Text(cx, 166, tip);
        v.Text(cx, 195, pad ? rules.pad : rules.mouse, ink, .85f);
        v.Text(cx, 226, "END8+:+1HP  AGI8+:+15%  INT8+:4PERKS", ink, .78f, .15f, 3);
    } else {
        v.Text(cx, 145, goal, ink, 1, .22f);
        v.Text(cx, 178, tip);
        v.Text(cx, 215, pad ? rules.pad : rules.mouse, ink, .85f);
    }
    const bool guide = full && FreeCursor(show);
    if (guide) v.Text(cx, 427, pad ? text.pad : text.keys, ink, .72f, 0.f, 3);
    controls::DrawButtons(v.pen, width, height, guide ? controls::fullIntroButtons : controls::introButtons,
                          choice, text.play, pause);
    v.Text(cx, 455, choice == 0 ? text.win : choice == 1 ? text.back : text.exit, ink, .78f);
    return frame;
}

} // namespace sth::intro
