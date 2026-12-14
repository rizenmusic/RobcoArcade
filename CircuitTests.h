#pragma once
#include "CircuitViews.h"
#include <cassert>
#include <initializer_list>
#include <random>

// Both reported layouts reach OUT via a shortcut. Replay clockwise clicks from
// those exact positions, including the fixed elbow and the remaining heat budget.
inline void TestHeliosShortcuts() {
    auto replay = [](helios::Masks masks, int inlet, int outlet, int fixed, std::array<int, 3> caps,
                     int charged, unsigned remaining, std::initializer_list<int> clicks) {
        helios::Game g;
        g.n = 5;
        g.level = 4;
        g.inlet = inlet;
        g.outlet = outlet;
        g.required = helios::kCaps[g.level];
        g.running = true;
        g.limit = 27000;
        g.heatMs = float(g.limit - remaining);
        g.fixedCount = 1;
        for (int i = 0; i < 25; ++i) {
            auto& c = g.board[i];
            c.mask = masks[i];
            c.hazard = c.mask == 15;
            c.fixed = c.hazard || i == fixed;
        }
        for (int i : caps) g.board[i].cap = true;
        assert(!helios::Trace(g) && g.missingCap && g.charged == charged);
        assert(g.board[outlet].live && !g.shorted);
        const auto frame = helios::View(g, 665, 476, "WIN", "LOSS");
        int highlighted = 0;
        for (const auto& b : frame.boxes) if (b.on) {
            assert(b.depth != helios::z::tip);
            if (b.depth == helios::z::flange && b.rgb == circuitview::amber && b.height > 2.6f) {
                const int i = g.Pick({b.x, b.y});
                assert(i >= 0);
                const auto& cell = g.board[i];
                assert(cell.cap && !cell.live);
                ++highlighted;
            }
        }
        assert(highlighted == 4 * (g.required - charged));
        auto random = [](std::size_t n) { return n / 2; };
        for (int i : clicks) {
            assert(!g.winner && !g.board[i].fixed);
            helios::Step(g, g.now + 300, g.Centre(i), true, random);
        }
        assert(g.winner == 1 && !g.missingCap && g.charged == 3 && g.board[outlet].live);
    };
    replay({12,  6,  0, 15, 15,
            12,  5,  5, 10,  5,
             3, 12,  3,  0,  6,
            10,  3, 12,  6, 10,
            12,  9,  3,  9,  0},
           5, 19, 21, {6, 20, 22}, 1, 15000, {5, 0, 0, 0, 1, 11, 10, 15, 20, 20, 16});
    replay({12, 15, 10,  6,  6,
             5, 15,  6, 12,  5,
             3, 12,  5,  3,  9,
             0,  3,  9,  6,  9,
             0,  0,  6,  5,  9},
           0, 4, 24, {11, 13, 23}, 2, 6000, {17, 17, 17, 22, 22, 22, 23, 19, 19, 19, 18, 18, 18, 13});
}

inline void TestHeliosLayers() {
    assert(arcade::Beam{}.depth == 2.f && arcade::Box{}.depth == 3.f);
    helios::Game g;
    g.outlet = 3;
    g.board[0].mask = 10;
    g.board[1].mask = 15;
    g.board[1].hazard = true;
    g.pointer = g.Centre(0);
    assert(!helios::Trace(g) && g.shorted);
    g.now = 80;
    const auto draw = [&] { return helios::View(g, 665, 476, "WIN", "LOSS"); };
    const auto f = draw();

    // At the first cell's centre the pulse, live core, pipe, and selection all overlap.
    // A varying number of visible tiles must never decide their order.
    static_assert(1.f < helios::z::grid && helios::z::grid < helios::z::highlight);
    float selection = 0, body = 0, core = 0, pulse = 0, pointer = 0;
    for (const auto& b : f.beams) {
        if (!b.on || b.x != g.pointer.x || b.y != g.pointer.y) continue;
        if (b.thick == 10.f) body = b.depth;
        if (b.thick == g.Pitch() - 5.f) selection = b.depth;
    }
    for (const auto& b : f.boxes) {
        if (!b.on) continue;
        if (b.height == 3.6f && b.x == g.pointer.x) core = b.depth;
        if (b.width == 6.5f) pulse = b.depth;
        if (b.width == 5.5f) pointer = b.depth;
    }
    assert(selection > 1.f && selection < body && body < core && core < pulse && pulse < pointer && pointer < 5.f);
    float lead = 0, housing = 0, stripe = 0, backing = 0, sign = 0, arc = 0;
    for (const auto& b : f.beams) {
        if (!b.on || g.Pick({b.x, b.y}) != 1) continue;
        if (b.thick == 5.f) lead = b.depth;
        if (b.x == g.Centre(1).x && b.length == b.thick) housing = b.depth;
        if (b.rgb == circuitview::amber) stripe = b.depth;
    }
    for (const auto& b : f.boxes) {
        if (!b.on || g.Pick({b.x, b.y}) != 1) continue;
        if (b.width == 11.f && b.height == 17.f) backing = b.depth;
        if (b.rgb == circuitview::crimson) sign = b.depth;
        if (b.height == 2.f) arc = b.depth;
    }
    assert(lead > 1.f && lead < housing && housing < stripe && stripe < backing && backing < sign && sign < arc);

    // The old 9000 ms wrap put a new pulse on the inlet in the middle of a cycle.
    g.now = 9000;
    const auto later = draw();
    // Charges (a head and its fading tail) come last; every other box keeps its slot and depth.
    const auto charge = [](const arcade::Box& b) { return b.depth == helios::z::effect && b.width == b.height && b.angle == 0.f; };
    bool tail = false;
    for (std::size_t i = 0; i < f.boxes.size(); ++i) {
        const auto& b = f.boxes[i];
        if (!b.on) continue;
        if (charge(b)) {
            tail = true;
            continue;
        }
        assert(!tail);
        const auto& next = later.boxes[i];
        assert(next.on && b.depth == next.depth);
    }
    for (const auto& b : later.boxes)
        if (b.on && b.width == 6.5f) assert(g.Pick({b.x, b.y}) != 0);
    g.winner = 1;
    g.since = g.now - 350;
    const auto win = draw();
    assert(win.boxes[0].depth < win.boxes[1].depth && win.boxes[1].depth < win.boxes[2].depth);
}

inline void TestCircuits() {
    TestHeliosShortcuts();
    TestHeliosLayers();
    for (auto surface : {arcade::Point{920,630}, arcade::Point{1200,710}, arcade::Point{920,800}}) {
        const auto layout = helios::BoardLayout(surface.x,surface.y,true);
        assert(layout.sx == layout.sy);
        for (int n : {4,5}) {
            helios::Game board;
            board.n = n;
            const auto start = layout.Screen({helios::left,helios::top});
            const float size = layout.sx * helios::size;
            assert(std::abs(start.x*2 + size - surface.x) < .001f);
            assert(std::abs(start.y*2 + size - surface.y) < .001f);
            assert(size >= 519.99f);
            assert(board.Pick(layout.Local({start.x-1,start.y+1})) == -1);
            assert(board.Pick(layout.Local({start.x+size+1,start.y+1})) == -1);
            board.fixedCount = 2;
            board.required = 3;
            for (int mode=0; mode<4; ++mode) {
                board.shorted = mode==2;
                board.missingCap = mode==3;
                const auto f = helios::View(board,surface.x,surface.y,"W","L",mode==1,true,"PAUSE","REPAIR: 2 FIXED");
                int fields = 0;
                float right = 0;
                for (const auto& s : f.front) if (s.on && s.y>start.y+size) {
                    assert(s.font==3 && s.y==arcade::Terminal(surface.x,surface.y).Screen({0,603}).y && s.fit.width>0);
                    assert(s.x-s.fit.width/2>right && s.y+s.fit.height/2<surface.y);
                    right = s.x+s.fit.width/2;
                    if (fields==1) assert(s.text=="CAPS 0/3");
                    ++fields;
                }
                assert(fields==2 && right<surface.x);
                // The bonus list stands left of the board, dim, and inside the screen.
                bool bonus = false;
                for (const auto& s : f.back) if (s.on && s.text=="REPAIR: 2 FIXED")
                    bonus = s.fit.width>0 && s.x-s.fit.width/2>0 && s.x+s.fit.width/2<start.x
                            && s.y>start.y && s.y<start.y+size && s.alpha<.6f;
                assert(bonus);
            }
            board.missingCap = false;
            for (int i=0;i<n*n;++i) {
                board.selected = i;
                board.pointer = board.Centre(i);
                const auto p = layout.Screen(board.pointer);
                const auto f = helios::View(board,surface.x,surface.y,"WIN","LOSS",true,true);
                bool pointer = false, pause = false;
                for (const auto& box : f.boxes) if (box.on && box.depth == helios::z::pointer)
                    pointer = box.x == p.x && box.y == p.y && board.Pick(layout.Local({box.x,box.y})) == i;
                for (const auto& g : f.front) if (g.on && g.text == "[P] PAUSE")
                    pause = arcade::pauseHint.Contains(arcade::Terminal(surface.x,surface.y).Local({g.x,g.y}));
                assert(pointer && pause);
                for (float dx : {-.49f,.49f}) for (float dy : {-.49f,.49f})
                    assert(board.Pick(layout.Local({p.x+dx*size/n,p.y+dy*size/n})) == i);
            }
        }
    }
    using namespace hints;
    static_assert(ArcadeToken(ArcadeGame::Helios) == TokenKind::Helios);
    static_assert(ArcadeToken(ArcadeGame::Bankshot) == TokenKind::Bankshot);
    for (int id : {6, 7}) {
        ArcadeWeights w{};
        w[id - 1] = 1;
        auto kind = ArcadeToken(ArcadeGameForTerminal(w, 11));
        assert(StyleOf(kind) == Style::Arcade && IsArcadeToken(kind));
    }
    std::mt19937 rng(31337);
    auto random = [&](std::size_t n) {
        assert(n);
        return rng() % n;
    };
    for (int level = 0; level < 5; ++level) {
        for (int trial = 0; trial < 300; ++trial) {
            const unsigned start = trial % 2 ? 123u : 0xfffffe00u;
            const int repair = trial % 3 == 0 ? 49 : trial % 3 == 1 ? 50 : 80;
            helios::Masks solution{};
            auto g = helios::Start(start, level, repair, random, &solution);
            assert(!helios::Trace(g) && !g.powered);
            int locks = 0, burnt = 0, caps = 0, hazards = 0;
            for (int i = 0; i < g.n * g.n; ++i) {
                const auto& c = g.board[i];
                assert(g.Pick(g.Centre(i)) == i);
                if (c.fixed && !c.hazard) {
                    ++locks;
                    assert(c.mask == solution[i] && c.mask);
                    helios::Step(g, start, g.Centre(i), true, random);
                }
                if (!c.mask) {
                    ++burnt;
                    assert(!solution[i]);
                }
                if (c.hazard) {
                    ++hazards;
                    assert(!solution[i] && c.fixed && c.mask == 15u);
                }
                if (c.cap) {
                    ++caps;
                    assert(solution[i]);
                }
            }
            static constexpr int kExpectedBurnt[5] = {0, 0, 1, 2, 3};
            static constexpr int kExpectedHazards[5] = {0, 0, 0, 1, 2};
            assert(locks == trial % 3 && caps == g.required && burnt == kExpectedBurnt[level] &&
                   hazards == kExpectedHazards[level]);
            if (g.grace == 0) {
                helios::Step(g, start + 60000, {0, 0}, true, random);
                assert(!g.winner && !g.running);
            }
            const auto f = helios::View(g, 665, 476, "WIN", "LOSS");
            assert(f.front[0].on && !f.boxes.back().on && !f.beams.back().on);
            const auto full = helios::View(g,920,630,"WIN","LOSS",false,true);
            assert(full.front[0].text == "HELIOS CIRCUIT" && !full.front.back().on);
            assert(!full.boxes.back().on && !full.beams.back().on);
            for (int i = 0; i < g.n * g.n && !g.winner; ++i) {
                if (!solution[i]) continue;
                for (int k = 0; k < 3 && g.board[i].mask != solution[i] && !g.winner; ++k)
                    helios::Step(g, g.now + 100, g.Centre(i), true, random);
            }
            assert(g.winner == 1 && g.charged == caps && g.board[g.outlet].live);

            for (int room = 1; room <= 3; ++room) {
                bankshot::Game b;
                b.now = start;
                b.level = level;
                b.room = room;
                b.stats = {10, 10, 10};
                bankshot::Sights aims{};
                bankshot::Room(b, random, &aims);
                assert(b.count >= 3 && b.count <= int(b.nodes.size()));
                for (int i = 0; i < b.count; ++i) {
                    for (int j = 0; j < i; ++j)
                        assert(bankshot::Distance(b.nodes[i].pos, b.nodes[j].pos) > 55);
                }
                auto view = bankshot::View(b, 665, 476, "WIN", "LOSS");
                assert(view.front[0].on && !view.boxes.back().on && !view.beams.back().on);
                for (auto p : aims) {
                    if (b.cleared || !p.x) break;
                    const int shots = b.shots;
                    bankshot::Step(b, b.now + 10, p, true, random);
                    assert(b.flying && b.shots == shots - 1 && b.segments == 7);
                    for (int si = 0; si < b.segments; ++si) {
                        const auto& s = b.path[si];
                        const auto end = s.At(s.end);
                        assert(s.end > s.start && end.x >= bankshot::left - .01f && end.x <= bankshot::right + .01f);
                        assert(end.y >= bankshot::top - .01f && end.y <= bankshot::bottom + .01f);
                    }
                    for (int j = 0; j < 600 && (b.flying || b.ChainPending()); ++j)
                        bankshot::Step(b, b.now + (trial % 2 ? 50 : 9), p, j == 0, random);
                    assert(b.shots == shots - 1);
                }
                assert(b.leftAlive == 0 && b.cleared && b.winner == (room == 3 ? 1 : 0));
                bankshot::Step(b, b.now + 900, b.aim, false, random);
                if (room < 3) assert(b.room == room + 1 && !b.cleared && b.leftAlive > 0);
            }
        }
    }
    helios::Game circuit;
    circuit.outlet = 3;
    circuit.required = 1;
    for (int i = 0; i < 4; ++i)
        circuit.board[i].mask = 10;
    assert(!helios::Trace(circuit) && circuit.missingCap);
    circuit.board[2].cap = true;
    assert(helios::Trace(circuit) && circuit.charged == 1);
    circuit.board[1].mask = 5;
    assert(!helios::Trace(circuit) && circuit.charged == 0 && !circuit.board[2].live);
    auto g = helios::Start(0, 4, 0, random);
    helios::Step(g, 500, g.Centre(g.inlet), true, random);
    helios::Step(g, 500 + g.limit, g.Centre(g.inlet), true, random);
    assert(g.winner == 2);
    auto b = bankshot::Start(0, 3, random);
    b.count = b.leftAlive = 1;
    b.nodes[0] = {{100, 100}};
    b.shots = 1;
    bankshot::Step(b, 1, b.aim, true, random);
    bankshot::Step(b, 5000, b.aim, false, random);
    assert(b.winner == 2);
    b = bankshot::Start(0, 4, random);
    b.feedback.BeginFrame();
    float last = 0;
    for (int i = 0; i < 2; ++i) {
        b.now += 150;
        b.nodes[i].reactor = false;
        bankshot::Hit(b, b.nodes[i], random);
        bool heard = false;
        b.feedback.Flush(b.now, .5f, [&](unsigned form, float gain, int atten, float pitch) {
            assert(form == arcade::sfx::impact.form && gain == arcade::sfx::impact.gain * .5f);
            assert(atten == 1300 && pitch > last && pitch <= 1.525f);
            last = pitch;
            heard = true;
        });
        assert(heard);
    }
    b.feedback.Sound(arcade::sfx::shot);
    b.feedback.Flush(900, 0.f, [](unsigned, float, int, float) { assert(false); });

    // SPECIAL tests for Bankshot: PER, INT, LCK.
    auto bPer9 = bankshot::Start(0, 3, random, nullptr, {9, 5, 5});
    auto bPer10 = bankshot::Start(0, 3, random, nullptr, {10, 9, 10});
    assert(bPer9.RicochetPreviewLen() > 0.f && bPer9.RicochetPreviewLen() < bPer10.RicochetPreviewLen());
    assert(bPer9.MaxSegments() == 6 && bPer10.MaxSegments() == 7);
    assert(bPer9.ExplosiveChance() == 0 && bPer10.ExplosiveChance() == 20);
    auto bLuck = bankshot::Start(0, 3, random, nullptr, {10, 9, 10});
    bLuck.count = bLuck.leftAlive = 1;
    bLuck.shots = 1;
    const auto endPt = bankshot::Trace(bankshot::Direction({332.5f, 100.f}), 7)[6].At(
        bankshot::Trace(bankshot::Direction({332.5f, 100.f}), 7)[6].end);
    // Put a node off the ray but within luckBlastRadius of the final end point.
    bLuck.nodes[0] = {{std::clamp(endPt.x + 50.f, bankshot::left + 20.f, bankshot::right - 20.f),
                       std::clamp(endPt.y + 30.f, bankshot::top + 20.f, bankshot::bottom - 20.f)}};
    auto alwaysZero = [](std::size_t) { return std::size_t(0); };
    bankshot::Step(bLuck, 10, {332.5f, 100.f}, true, alwaysZero);
    assert(bLuck.explosive && bLuck.segments == 7);
    bankshot::Step(bLuck, 12000, {332.5f, 100.f}, false, alwaysZero);
    assert(bLuck.blastActive && bLuck.leftAlive == 0);

    // Helios hazard short-circuit test.
    helios::Game hz;
    hz.n = 4;
    hz.inlet = 0;
    hz.outlet = 3;
    hz.limit = 27000u;
    hz.board[0].mask = 5u; // N-S initially; rotating once makes it E-W (10u) -> hits hazard at 1!
    hz.board[1].mask = 15u;
    hz.board[1].hazard = true;
    hz.board[1].fixed = true;
    helios::Step(hz, 100, hz.Centre(0), true, random);
    assert(hz.shorted && hz.heatMs >= 3500.f);
}
