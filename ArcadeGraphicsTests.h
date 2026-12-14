#pragma once
#include "SectorTests.h"
#include <cassert>

inline void TestArcadeGraphics()
{
    using namespace arcade::gfx;
    arcade::Frame frame{};
    arcade::Painter p{frame};
    const Canvas c{p,2,.5f};
    const auto local = c.Offset({10,12}).At(2.75f);
    local.Rect({4,4},8,6,{0x123456,.4f,-.6f});
    local.Line({1,2},{4,18},4,{0x112233});
    local.TextBehind({4,4},"0A10",{0,.3f});
    const auto& box = frame.boxes[0];
    const auto& beam = frame.beams[0];
    assert(box.x == 28 && box.y == 8 && box.width == 16 && box.height == 3);
    assert(box.depth == 2.75f && box.rgb == 0x123456 && box.white == -.6f && box.alpha == .4f);
    assert(beam.x == 25 && beam.y == 11 && beam.length == 10 && beam.thick == 2);
    assert(std::fabs(beam.angle-std::atan2(8.f,6.f)) < .0001f && beam.depth == box.depth);
    assert(frame.back[0].text == "0A10" && frame.back[0].x == 28 && frame.back[0].y == 8);
    c.Line({0,0},{0,0},1,{});
    c.Rect({0,0},0,5,{});
    c.Rect({0,0},5,5,{0,0});
    assert(p.beams == 1 && p.boxes == 1);
    Ring(c,{50,50},30,2,{},8);
    Gradient(c,{20,20},20,20,4,{0,.8f},.2f);
    assert(p.beams == 9 && p.boxes == 5 && frame.boxes[1].alpha == .8f);
    assert(std::fabs(frame.boxes[4].alpha-.2f) < .0001f);
    assert(Progress(0,0) == 1 && Progress(50,100) == .5f && Progress(99,80) == 1);
    assert(Smooth(-1) == 0 && Smooth(.5f) == .5f && EaseOut(.5f) == .75f);
    assert(Pulse(0,0) == 0 && Pulse(0,100) == 0 && Pulse(50,100) > .999f);
    Impact(c,{50,50},40,200,200,{});
    assert(p.beams == 9 && p.boxes == 5);
    Impact(c,{50,50},40,25,200,{});
    assert(p.beams == 19 && p.boxes == 8);
    p.beams = arcade::kBeams-1;
    p.boxes = arcade::kBoxes-1;
    p.back = arcade::kBackGlyphs;
    GlowLine(c,{0,0},{10,10},2,{});
    Brackets(c,{30,20},16,20,4,1,{});
    Ring(c,{0,0},8,2,{});
    CornerWeb(c,{0,0},150,120,10,{});
    ScanGrid(c,{0,0},120,80,100,{});
    c.TextBehind({0,0},"overflow",{});
    assert(c.Fits(1,1) && !c.Fits(1,1,1));
    assert(!frame.beams.back().on && !frame.boxes.back().on);
}

inline void TestSectorArt()
{
    using namespace sector;
    std::mt19937 rng(24);
    auto roll = [&](std::size_t n) { return rng()%n; };
    {
        auto glitch = SectorFight(Boss::Glitch,4,10000,roll);
        glitch.safeUntil = 60000;
        glitch.glitch.guard = 0;
        bool sawIdle = false, sawSquint = false;
        for (unsigned ms=10000; ms<18800; ms+=16) {
            Step(glitch,ms,460,roll);
            const auto f = View(glitch,665,476,"WIN","LOSE");
            assert(!f.boxes.back().on && !f.beams.back().on && !f.back.back().on && !f.front.back().on);
            for (const auto& beam : f.beams) if (beam.on) {
                assert(std::isfinite(beam.angle) && beam.length > 0 && beam.thick > 0);
                if (beam.depth < 1) assert(beam.alpha < .15f);
            }
            // The backdrop is a faint signal readout, never a lit glyph in the dodge lane.
            assert(std::any_of(f.back.begin(),f.back.end(),[](const auto& glyph) {
                return glyph.on && glyph.alpha <= .15f && glyph.text.rfind("SYNC",0) == 0;
            }));
            for (const auto& glyph : f.front) if (glyph.on && glyph.text == "IDLE") {
                sawIdle = true;
                assert(!glitch.glitch.sniper.active() && !glitch.glitch.bomb.impact && glitch.attacker < 0);
            }
            // Mood lives in the eye: it squints while the sniper traces.
            if (glitch.glitch.sniper.tracking) sawSquint |= art::EyeOf(glitch,ms-glitch.start).open < .6f;
        }
        assert(sawIdle && sawSquint);
    }
    auto g = SectorFight(Boss::Arachnid,4,10000,roll);
    g.safeUntil = 120000;
    g.nextShot = 120000;
    g.hull = g.maxHull/2;
    bool sawWeb = false, sawCocoon = false, sawSlam = false;
    for (unsigned ms=10000; ms < 22000; ms+=16) {
        Step(g,ms,460,roll);
        const auto f = View(g,665,476,"WIN","LOSE");
        assert(!f.boxes.back().on && !f.beams.back().on && !f.back.back().on);
        for (const auto& b : f.beams) if (b.on)
            assert(b.length > 0 && b.thick > 0 && std::isfinite(b.angle) && std::isfinite(b.x+b.y));
        for (const auto& b : f.boxes) if (b.on)
            assert(b.width > 0 && b.height > 0 && b.alpha > 0 && b.alpha <= 1);
        if (g.spider.guideAt <= ms && ms < g.spider.clearAt) {
            sawWeb = true;
            assert(std::count_if(f.boxes.begin(),f.boxes.end(),[](const auto& b) {
                return b.on && b.rgb == kSafe && b.depth == z::core;
            }) == 8);
        }
        for (const auto& pod : g.spider.cocoons)
            if (pod.alive && pod.hatchAt <= ms+800) sawCocoon = true;
        for (const auto& slam : g.spider.slams) if (slam.on && ms >= slam.hitAt) {
            sawSlam = true;
            assert(std::any_of(f.beams.begin(),f.beams.end(),[&](const auto& b) {
                if (!b.on || b.rgb != kDanger || b.depth != z::backing) return false;
                return std::fabs(b.x+std::cos(b.angle)*b.length/2-slam.x*665/kWidth) < .01f &&
                       std::fabs(b.y+std::sin(b.angle)*b.length/2-(kDeck+4)*476/kHeight) < .01f;
            }));
        }
    }
    assert(sawWeb && sawCocoon && sawSlam);

    // Deliberately impossible overlap. Even if FX do not fit, the whole volley,
    // pilot and HUD must be present. No additional RNG calls or simulation steps.
    for (auto& s : g.hostile) s = {true,200,300,130,380};
    for (auto& s : g.shots) s = {true,300,420,0,-810};
    for (auto& s : g.spider.cocoons) s = {true,1,2,320,280,280,g.now+300};
    for (auto& s : g.spider.spiderlings) s = {true,500,300};
    for (auto& s : g.spider.webs) s = {true,400,80,g.now+250};
    for (auto& s : g.spider.slams) s = {true,280,g.now-600,g.now-50,g.now+150,true,0};
    const auto f = View(g,kWidth,kHeight,"WIN","LOSE");
    assert(f.front[0].text == "ARACHNID");
    assert(std::count_if(f.boxes.begin(),f.boxes.end(),[](const auto& b) {
        return b.on && b.depth == z::shots && b.rgb == kDanger && b.width == 11;
    }) == static_cast<int>(g.hostile.size()));
    assert(std::any_of(f.boxes.begin(),f.boxes.end(),[&](const auto& b) {
        return b.on && b.depth == z::playerCore && b.x == g.ship;
    }));
}
