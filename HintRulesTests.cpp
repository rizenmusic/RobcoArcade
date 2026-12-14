#include "HintRules.h"
#include "Decrypt.h"
#include "ArcadeInput.h"
#include "ArcadeIntro.h"
#include "Pong.h"
#include "SectorTests.h"
#include "ArcadeGraphicsTests.h"
#include "Lucky21Tests.h"
#include "HordeTests.h"
#include "CircuitTests.h"
#include "ArcadeFeedbackTests.h"
#include "TileShaderPatch.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

using namespace hints;

static_assert(HintColor({33, 231, 121}) == kAmber);
static_assert(HintColor({255, 255, 255}) == kAmber);
static_assert(HintColor(kAmber) == kCyan);
static_assert(HintColor({180, 214, 150}) == kLilac);
static_assert(HintColor(kCyan) == kAmber);
static_assert(HintColor(kLilac) == kAmber);

static_assert(HintCount(24.99f, 4) == 0);
static_assert(HintCount(25, 4) == 1 && HintCount(50, 4) == 2 && HintCount(75, 4) == 3);
static_assert(HintCount(25, 3) == 1 && HintCount(50, 3) == 2 && HintCount(75, 3) == 2);
static_assert(HintCount(25, 2) == 1 && HintCount(50, 2) == 1 && HintCount(75, 2) == 2);
static_assert(HintCount(25, 12) == 3 && HintCount(50, 12) == 6 && HintCount(99.99f, 12) == 9);
static_assert(HintCount(50, 0) == 0);
static_assert(HintCount(100, 3) == kSlots && HintCount(100, 0) == kSlots);
static_assert(HasClosingBracket("(#)", 0));
static_assert(HasClosingBracket("[+]", 0));
static_assert(HasClosingBracket("{@}", 0));
static_assert(HasClosingBracket("<->", 0));
static_assert(!HasClosingBracket("(ABC)", 0));
static_assert(!HasClosingBracket("[xyz]", 0));
static_assert(!HasClosingBracket("{]", 0));

static void TestArcadeIntros()
{
    using namespace sth;
    using namespace sth::controls;
    Input state;
    const auto open = [&] {
        state = {};
        state.screen = controls::Screen::Intro;
    };
    const auto poll = [&](unsigned keys, arcade::Point p = outside, bool active = true) {
        return state.Poll(active, keys, p, false);
    };
    const arcade::Point play{332, introButtons.Y(0)}, back{332, introButtons.Y(1)};
    open();
    assert(poll(Accept) == Result::Wait && poll(Accept) == Result::Menu);
    assert(poll(Pause) == Result::Menu && poll(0) == Result::Menu);
    assert(poll(Accept) == Result::Start && !state.InMenu());
    assert(poll(Accept) == Result::Wait && poll(Accept) == Result::Play && !state.pressed);
    assert(poll(Pause) == Result::Menu && poll(Cancel) == Result::Resume);
    open();
    assert(poll(Mouse, play) == Result::Wait && poll(0, play) == Result::Menu);
    assert(poll(Mouse, play) == Result::Menu && poll(0, back) == Result::Menu);
    assert(poll(Mouse, play) == Result::Menu && poll(0, play, false) == Result::Wait);
    assert(poll(Accept, play) == Result::Wait && poll(Accept, play) == Result::Menu);
    assert(poll(Mouse, play) == Result::Menu && poll(0, play) == Result::Start);
    open();
    poll(0);
    assert(poll(Down) == Result::Menu && poll(Accept) == Result::Words);
    open();
    poll(0);
    assert(poll(Cancel) == Result::Words);
    open();
    poll(0);
    assert(poll(Mouse, back) == Result::Menu && poll(0, back) == Result::Menu);
    assert(state.InMenu() && poll(0, back) == Result::Words);
    open();
    poll(0);
    assert(poll(Up) == Result::Menu && poll(Accept) == Result::Exit);

    const IntroText text;
    const std::array<std::string, 5> pause{"PAUSED","RESUME","RETURN TO HACKING","EXIT TERMINAL","SPENT"};
    assert(ArcadeShow(TokenKind::Count) == Show::None);
    for (std::size_t i = 0; i < kArcadeGames; ++i) {
        const auto show = ArcadeShow(ArcadeToken(static_cast<ArcadeGame>(i)));
        assert(IsArcade(show) && &text.For(show) == &text.rules[i]);

        // Same board across previews. A direct launch plants the arcade first,
        // while a token launch may already have unrelated bonuses before it.
        for (bool direct : {false, true}) {
            Snapshot field;
            field.fill('.');
            Positions taken, used;
            const auto first = [](std::size_t) { return std::size_t{0}; };
            const auto kind = ArcadeToken(static_cast<ArcadeGame>(i));
            auto tokens = PlantToken(field, direct ? kind : TokenKind::Lucky, taken, first);
            const auto other = PlantToken(field, direct ? TokenKind::Lucky : kind, taken, first);
            tokens.insert(tokens.end(), other.begin(), other.end());
            assert(tokens.size() == 2);
            const std::size_t index = direct ? 0 : 1;
            const auto slot = tokens[index].start;
            for (int preview = 0; preview < 3; ++preview) {
                open();
                poll(0);
                assert(poll(Down) == Result::Menu && poll(Accept) == Result::Words);
                assert(ArcadeShow(tokens[index].kind) == show && TokenGlyphs(tokens, used)[slot] == Style::Arcade);
            }
            open();
            poll(0);
            assert(poll(Accept) == Result::Start);
            assert(ClaimArcadeToken(show, tokens, used) == index);
            assert(used.count() == 1 && used[slot] && TokenGlyphs(tokens, used)[slot] == Style::Normal);
            assert(ClaimArcadeToken(show, tokens, used) == tokens.size());
            assert(used.count() == 1 && !used[tokens[1-index].start]);
        }
        for (int skill = 0; skill < 5; ++skill) for (bool pad : {false,true}) for (int choice = 0; choice < 3; ++choice) {
            const auto frame = intro::Frame(show,1330,952,choice,skill*671,pad,skill,9,text,pause);
            bool buttons[3]{}, guide = false;
            assert(frame.front[0].text == ArcadeTitle(show));
            for (const auto& glyph : frame.front) {
                if (!glyph.on) continue;
                assert(!glyph.text.empty() && glyph.text.size() <= 37 && glyph.text.find("%d") == std::string::npos);
                const auto p = Local({glyph.x,glyph.y}, {},1330,952);
                const int button = ButtonAt(p, introButtons);
                if (button >= 0) {
                    assert(glyph.text == (button ? pause[button+1] : text.play));
                    assert((glyph.alpha == 1) == (choice == button));
                    buttons[button] = true;
                }
                if (glyph.text == (pad ? text.For(show).pad : text.For(show).mouse)) guide = true;
            }
            assert(buttons[0] && buttons[1] && buttons[2] && guide);
            assert(!frame.boxes.back().on && !frame.beams.back().on);
            const auto& goal = text.For(show).goal;
            const auto has = [&](const std::string& line) {
                return std::any_of(frame.front.begin(), frame.front.end(), [&](const auto& g) { return g.on && g.text == line; });
            };
            assert(has(choice == 0 ? text.win : choice == 1 ? text.back : text.exit));
            if (show == Show::SectorZero) {
                assert(has(goal));
                const auto boss = intro::Frame(show,1330,952,choice,0,pad,skill,9,text,pause,true,true);
                assert(std::any_of(boss.front.begin(), boss.front.end(), [&](const auto& g) {
                    return g.on && g.text == WithNumber(text.sectorBossGoal, skill + 1);
                }));
            }
            if (show == Show::Pong) assert(has(WithNumber(goal, 9)));
            if (show == Show::FeralHorde) assert(has(WithNumber(goal, horde::kSkills[skill].waveCount)));
            if (show == Show::Decrypt) assert(has(WithNumber(goal, int(decrypt::SkillFor(skill).durationMs/1000))));
            if (show == Show::Helios && skill >= 3) assert(has(WithNumber(text.caps, helios::kCaps[skill])));
            if (show == Show::Bankshot) assert(has(WithNumber(text.For(show).tip, bankshot::ShotsPerRoom(skill))));
        }
    }
}

static void TestArcadeControls()
{
    using namespace sth;
    using namespace sth::controls;
    for (auto show : {Show::Pong, Show::Decrypt, Show::SectorZero, Show::FeralHorde, Show::Bankshot}) {
        assert(BlockPower(show, false) && !FreeCursor(show));
        assert(!BlockPower(show, true));
    }
    for (auto show : {Show::None, Show::Matrix, Show::Lucky21, Show::Helios})
        assert(!BlockPower(show, false) && !BlockPower(show, true));
    assert(FreeCursor(Show::Lucky21) && FreeCursor(Show::Helios));
    assert(!DirectPlay(false, true, 5, kArcadeWeights));
    assert(!DirectPlay(true, false, 5, kArcadeWeights));
    assert(!DirectPlay(true, true, 0, {}));
    assert(DirectPlay(true, true, 4, {}));
    for (std::size_t i = 0; i < kArcadeGames; ++i) {
        ArcadeWeights weights{};
        weights[i] = 1;
        assert(DirectPlay(true, true, 0, weights));
        for (unsigned id = 1; id <= 100; ++id)
            assert(ArcadeGameForTerminal(weights, id) == static_cast<ArcadeGame>(i));
    }

    Input state;
    const auto poll = [&](unsigned keys, arcade::Point cursor = outside, bool active = true) {
        return state.Poll(active, keys, cursor, false);
    };
    assert(poll(Pause) == Result::Wait && poll(Pause) == Result::Play);
    assert(poll(0) == Result::Play && poll(Pause) == Result::Menu);
    assert(poll(Pause) == Result::Menu && state.choice == 0);
    assert(poll(Down) == Result::Menu && state.choice == 1);
    assert(poll(Down) == Result::Menu && state.choice == 1);
    assert(poll(Cancel) == Result::Resume && !state.InMenu());
    assert(poll(Accept) == Result::Wait && poll(Accept) == Result::Play && !state.pressed);
    assert(poll(0, outside, false) == Result::Wait && poll(Pause) == Result::Wait);
    assert(poll(Pause) == Result::Play && !state.InMenu());
    assert(poll(0) == Result::Play && poll(Pause) == Result::Menu);
    assert(poll(Up) == Result::Menu && state.choice == 2);
    assert(poll(Accept) == Result::Exit);

    state = {};
    poll(0);
    assert(state.Poll(true, Mouse, outside, true) == Result::Menu);
    const arcade::Point words{332, pauseButtons.Y(1)};
    assert(poll(0, words) == Result::Menu);
    assert(poll(Mouse, words) == Result::Menu && poll(0, outside) == Result::Menu);
    assert(poll(Mouse, words) == Result::Menu && poll(0, words) == Result::Menu);
    assert(state.InMenu() && poll(0) == Result::Words && !state.InMenu());
    state = {};
    poll(0);
    poll(Pause);
    poll(Down);
    assert(poll(Accept) == Result::Words);
    assert(ButtonAt(outside, pauseButtons) == -1 && CardAt(outside) == -1 && CardAt({332, 300}) == -1);
    assert(CardAt({224, 431}) == -1);
    for (auto show : {Show::Lucky21, Show::Helios}) {
        const IntroText text;
        const auto guide = intro::Frame(show,920,630,0,250,false,2,3,text,{"PAUSE","RESUME","WORDS","EXIT","SPENT"},true);
        int found = 0;
        for (const auto& glyph : guide.front) {
            if (!glyph.on) continue;
            const auto p = Local({glyph.x,glyph.y}, {},920,630);
            const auto hit = ButtonAt(p,fullIntroButtons);
            if (glyph.text == text.keys) {
                assert(p.y > fullIntroButtons.Y(2) + fullIntroButtons.height/2 + 15);
                ++found;
            }
            if (hit < 0) continue;
            assert(glyph.text == (hit == 0 ? "PLAY" : hit == 1 ? "WORDS" : "EXIT"));
            Input in;
            in.screen = controls::Screen::Intro;
            in.Poll(true,0,p,false,fullIntroButtons);
            in.Poll(true,Mouse,p,false,fullIntroButtons);
            auto result = in.Poll(true,0,p,false,fullIntroButtons);
            if (hit == 1) result = in.Poll(true,0,p,false,fullIntroButtons);
            assert(result == (hit == 0 ? Result::Start : hit == 1 ? Result::Words : Result::Exit));
            ++found;
        }
        assert(found == 4);
    }
    for (auto surface : {arcade::Point{920,630}, arcade::Point{1200,710}, arcade::Point{920,800}}) {
        const auto layout = arcade::Terminal(surface.x,surface.y);
        const auto table = lucky21::View({},surface.x,surface.y,"WIN","LOSE",true);
        int found = 0;
        for (const auto& glyph : table.front) {
            if (!glyph.on) continue;
            const auto p = layout.Local({glyph.x,glyph.y});
            if (glyph.text == "[P] PAUSE") {
                assert(arcade::pauseHint.Contains(p) && CardAt(p,true) < 0);
                ++found;
            }
            const int hit = CardAt(p,true);
            if (hit < 0) continue;
            assert(glyph.text.front() == '1' + hit);
            ++found;
        }
        assert(found == 4 && CardAt({310,579},true) == -1);
    }
    for (int i = 0; i < 3; ++i) {
        const auto frame = MenuFrame(665, 476, i, {"PAUSED","PLAY","WORDS","EXIT","SPENT"});
        assert(frame.front[i+1].on && ButtonAt({frame.front[i+1].x,frame.front[i+1].y}, pauseButtons) == i);
        assert(frame.front[4].on == (i == 1));
        assert(CardAt(Local({32.f + (117 + i * 215) * 2,1060}, {32,198},1330,952)) == i);
    }
    helios::Game circuit;
    for (int n : {4, 5}) {
        circuit.n = n;
        for (int i = 0; i < n*n; ++i) {
            const auto p = circuit.Centre(i);
            assert(circuit.Pick(Local({32+p.x, 198+p.y}, {32,198}, 665,476)) == i);
        }
        assert(circuit.Pick(outside) == -1);
    }
    assert(Stick(4500, -1200, 7849).x == 0);
    assert(Stick(0,32767,8689).y == -1);
    auto stick = Stick(32767,32767,7849);
    assert(std::abs(std::hypot(stick.x,stick.y)-1.f) < .0001f);
    arcade::Point direction{1,0};
    const arcade::Bounds bounds{8,42,657,468};
    auto aim = Aim({640,60}, direction, stick, bounds);
    assert(std::abs(aim.x - 657) < .001f && std::abs(aim.y - 43) < .001f);
    aim = Aim({300,250}, direction, {}, bounds);
    assert(aim.x > 370 && aim.y < 180);
    auto game = horde::Start(0, 2, 123, 5, 0);
    game.now = horde::kSlotMs;
    const auto start = game.player;
    auto random = [](std::size_t) { return std::size_t{0}; };
    horde::Step(game, game.now + 16, Stick(-32768,0,7849), {start.x, start.y-90}, random);
    assert(game.player.x < start.x && game.player.y == start.y && game.facing < -1.5f);
}

int main()
{
    TestArcadeControls();
    TestArcadeIntros();
    Board board{};
    board[0] = "((.)[]...<";
    board[1] = ">...{.WORD}";
    board[kRowsPerColumn] = "{.!}";
    assert(FindHints(board, {}, 0).none());

    const auto firstThree = FindHints(board, {}, 3);
    assert(firstThree.count() == 3);
    assert(firstThree[0] && firstThree[1] && firstThree[4]);

    const auto all = FindHints(board, {}, kSlots);
    const auto rightColumn = kRowsPerColumn * kCharsPerRow;
    assert(all.count() == 4 && all[rightColumn] && !all[9]);

    Positions used;
    used.set(1);
    const auto afterUse = FindHints(board, used, kSlots);
    assert(afterUse.count() == 3 && !afterUse[1]);
    assert((afterUse & firstThree).count() == 2);

    board[1] = ">...{.....}";
    assert(FindHints(board, used, kSlots)[kCharsPerRow + 4]);

    // The coordinates used by the terminal are glyph indices, including the address prefix.
    constexpr std::size_t opening = 6;
    constexpr std::size_t rejectedLetter = 11;
    const Rgb green{33, 231, 121};
    RowStyles styles{};
    styles[opening] = Style::Hint;
    styles[rejectedLetter] = Style::Rejected;
    const auto colors = VertexColors(styles, green);
    const auto base = colors[kAddressPrefix * 4];
    for (std::size_t glyph = 0; glyph < kAddressPrefix + kCharsPerRow; ++glyph) {
        for (std::size_t vertex = 0; vertex < 4; ++vertex) {
            const auto color = colors[glyph * 4 + vertex];
            if (glyph == kAddressPrefix + opening) {
                assert(color.red == 1.0f && color.green < base.green);
            } else if (glyph == kAddressPrefix + rejectedLetter) {
                assert(color.red < base.red && color.green < base.green && color.blue < base.blue);
            } else if (glyph < kAddressPrefix) {
                // Addresses fade with the junk.
                assert(color.green < base.green && color.green > colors[(kAddressPrefix + rejectedLetter) * 4].green);
            } else {
                assert(color.red == base.red && color.green == base.green && color.blue == base.blue);
            }
            assert(color.alpha == base.alpha);
        }
    }

    // Alpha-only fallback: white RGB everywhere, dimmed glyphs only get fainter.
    const auto faint = VertexColors(styles, green, false);
    for (std::size_t glyph = 0; glyph < kAddressPrefix + kCharsPerRow; ++glyph) {
        const auto color = faint[glyph * 4];
        assert(color.red == 1.0f && color.green == 1.0f && color.blue == 1.0f);
        const float alpha = glyph == kAddressPrefix + rejectedLetter ? kRejectedScale
                          : glyph < kAddressPrefix ? kJunkScale : 1.0f;
        assert(color.alpha == alpha);
    }

    // Junk at brightness 1 is as bright as the words.
    const auto bright = VertexColors(styles, green, true, Look{1.0f, kRejectedScale});
    assert(bright[0].green == bright[kAddressPrefix * 4].green);

    // Smileys and the letters they open: their own colour, unlike ink and hint.
    {
        RowStyles faces{};
        faces[0] = Style::Smiley;
        faces[1] = Style::Reveal;
        faces[2] = Style::Hint;
        const auto lit = VertexColors(faces, green);
        const auto smileyGlyph = lit[kAddressPrefix * 4];
        const auto revealGlyph = lit[(kAddressPrefix + 1) * 4];
        const auto hintGlyph = lit[(kAddressPrefix + 2) * 4];
        assert(smileyGlyph.red == revealGlyph.red && smileyGlyph.blue == revealGlyph.blue);
        assert(smileyGlyph.blue != hintGlyph.blue || smileyGlyph.red != hintGlyph.red);
        static_assert(SmileyColor({33, 231, 121}, kAmber) == kLilac);
        static_assert(SmileyColor(kAmber, kCyan) == kLilac);
        static_assert(!(SmileyColor({255, 255, 255}, kAmber) == kAmber));
    }

    // Shader swap: comment blocks are ignored, the replacement differs from the stock program.
    {
        using namespace tile_shader;
        constexpr auto size = sizeof(kStockVertexColor) / sizeof(kStockVertexColor[0]);
        std::vector<std::uint32_t> withComment(kStockVertexColor, kStockVertexColor + size);
        withComment.insert(withComment.begin() + 1, {0x0002FFFEu, 0x42415443u, 0x0u});
        assert(IsStockVertexColor(withComment.data(), withComment.size()));
        assert(!IsStockVertexColor(kPerGlyphRgb, sizeof(kPerGlyphRgb) / sizeof(kPerGlyphRgb[0])));
        assert(!IsStockVertexColor(kStockVertexColor, size - 1));
    }

    assert(LoggedGuess(">LOOKING", 7) == "LOOKING");
    assert(LoggedGuess(">LOOKING (1/7)", 7) == "LOOKING");
    assert(LoggedGuess("> LOOKING [0/7]", 7) == "LOOKING");
    assert(LoggedGuess("LOOKING (2/7)", 7) == "LOOKING");
    assert(LoggedGuess(">LOCKINGS", 7).empty());
    assert(LoggedGuess(">3/7 correct.", 7).empty());
    assert(LoggedGuess(">Dud removed.", 7).empty());
    assert(LoggedGuess(">[#%]", 7).empty());

    Board guesses{};
    guesses[0] = "0#PASSWORD#.";
    guesses[kRowsPerColumn - 1] = "#...#..##LOO";
    guesses[kRowsPerColumn] = "KING#NEVER..";
    const auto original = CopyBoard(guesses);
    const auto wrong = WordPositions(original, "LOOKING");
    const auto split = kRowsPerColumn * kCharsPerRow;
    assert(wrong.count() == 7 && wrong[split - 3] && wrong[split + 3]);
    assert(!wrong[split - 4] && !wrong[split + 4]);
    assert(WordPositions(original, "LOOK").none());
    assert(WordPositions(original, "PASS").none());
    assert(WordPositions(original, "PASSWORD").count() == 8);

    // Stewie can replace some letters with dots after a guess.
    guesses[kRowsPerColumn] = "K.N.#NEVER..";
    Marks marks;
    marks.rejected = wrong;
    const auto right = StylesForRow(guesses, kRowsPerColumn, marks);
    assert(right[0] == Style::Rejected && right[1] == Style::Junk);
    assert(right[2] == Style::Rejected && right[4] == Style::Junk);
    assert(right[5] == Style::Normal);

    // Smileys: only in letter-free spots, and every other bracket of the row keeps its meaning.
    {
        Snapshot field{};
        field.fill('#');
        const auto put = [&](std::size_t row, std::string_view text) {
            text.copy(field.data() + row * kCharsPerRow, text.size());
        };
        put(0, "##WORD######");
        assert(!CanPlaceToken(field, 0, 0, "(^_^)"));  // Over a letter.
        assert(CanPlaceToken(field, 0, 6, "(^_^)"));
        assert(!CanPlaceToken(field, 0, 8, "(^_^)"));  // Past the row end.
        put(1, "(#####)#####");
        assert(!CanPlaceToken(field, 1, 3, "[*_*]"));  // Would cut the old (...) chain.
        put(2, "(###########");
        assert(!CanPlaceToken(field, 2, 5, "(^_^)"));  // Its ")" would close the old "(".
        assert(CanPlaceToken(field, 2, 5, "[*_*]"));
        put(3,"<##########>");
        assert(!CanPlaceToken(field,3,4,TokenKind::Bankshot));
        put(3,"<>##########");
        assert(CanPlaceToken(field,3,4,TokenKind::Bankshot));
        for (const auto& face : kTokenFrames) {
            for (const auto frame : {face.rest, face.alt}) {
                assert(frame.size() == face.rest.size() && frame.size() >= 3 && HasClosingBracket(frame, 0));
                assert(frame.front() == face.rest.front() && frame.back() == face.rest.back());
                for (std::size_t index = 0; index < frame.size(); ++index) {
                    const char glyph = frame[index];
                    assert(std::string_view("!@#$%^*()_+=-~`[]{}|;':,./<>?\\\"0123456789").find(glyph) != std::string_view::npos);
                    if (index && index + 1 < frame.size()) {
                        if (face.rest == "[/>]" && index == 2) assert(glyph == '>');
                        else assert(!IsBracket(glyph));
                    }
                }
            }
        }
        // Both frames must fit: "(" left open before the spot would close at a grimace's ")".
        assert(!CanPlaceToken(field, 2, 5, TokenKind::Attempts));
        assert(CanPlaceToken(field, 2, 5, TokenKind::Letters));

        // Kinds by weight.
        SmileyWeights weights{1, 0, 2, 0, 1};
        auto roll = [](std::size_t value) { return [value](std::size_t) { return value; }; };
        assert(DrawSmileyKind(weights, roll(0)) == TokenKind::Duds);
        assert(DrawSmileyKind(weights, roll(1)) == TokenKind::Attempts);
        assert(DrawSmileyKind(weights, roll(2)) == TokenKind::Attempts);
        assert(DrawSmileyKind(weights, roll(3)) == TokenKind::Jackpot);
        assert(DrawSmileyKind(SmileyWeights{}, roll(0)) == TokenKind::Count);

        std::size_t calls = 0;
        auto first = [&](std::size_t) { ++calls; return std::size_t{0}; };
        const auto planted = PlantToken(field, TokenKind::Letters, first);
        assert(planted.size() == 1 && calls == 1 && planted[0].kind == TokenKind::Letters);
        const auto a = planted[0].start;
        assert(std::string_view(field.data() + a, LengthOf(TokenKind::Letters)) == FramesOf(TokenKind::Letters).rest);
        assert(PlantToken(field, TokenKind::Count, first).empty());
        const auto styledCount = [](const std::array<Style, kSlots>& glyphs) {
            std::size_t count = 0;
            for (const auto style : glyphs) count += style != Style::Normal;
            return count;
        };
        Positions spent;
        assert(styledCount(TokenGlyphs(planted, spent)) == LengthOf(TokenKind::Letters));
        assert(TokenGlyphs(planted, spent)[a] == Style::Smiley);
        spent.set(a);
        assert(styledCount(TokenGlyphs(planted, spent)) == 0);
        assert(TokenOpenings(planted).count() == 1);

        Board rows{};
        for (std::size_t row = 0; row < kRows; ++row) rows[row] = RowOf(field, row);
        assert(FindHints(rows, {}, kSlots)[a]);
        assert(!FindHints(rows, TokenOpenings(planted), kSlots)[a]);

        Snapshot letters{};
        letters.fill('A');
        assert(PlantToken(letters, TokenKind::Duds, first).empty());
    }

    // Revealing password letters: the ones most live words share, but never one all share.
    {
        Snapshot field{};
        field.fill('.');
        const auto put = [&](std::size_t at, std::string_view text) { text.copy(field.data() + at, text.size()); };
        put(3, "SHOWN");
        put(10, "SHINY");      // Wraps into the next row: slots 10..14.
        put(30, "STAND");
        put(40, "SHORE");
        put(60, "TOOLONGWORD");
        const auto starts = WordStarts(field, 5);
        assert(starts.size() == 4 && starts[0] == 3 && starts[1] == 10 && starts[2] == 30);

        // Against SHINY, STAND, SHORE: S is shared by all three (tells nothing), H by two,
        // O by one, W and N by none. So H comes first, then O.
        Positions noneRejected;
        auto any = [](std::size_t) { return std::size_t{0}; };
        const auto picked = ChooseReveals(field, "SHOWN", noneRejected, {}, 2, any);
        assert(picked.size() == 2 && picked[0] == 1 && picked[1] == 2);

        // A rejected word no longer counts: without SHORE, only H is shared (by SHINY).
        Positions rejected;
        for (std::size_t index = 40; index < 45; ++index) rejected.set(index);
        std::size_t tie = 0;
        auto second = [&](std::size_t count) { tie = count; return count - 1; };
        const auto afterReject = ChooseReveals(field, "SHOWN", rejected, {}, 1, second);
        assert(afterReject.size() == 1 && tie == 1 && afterReject[0] == 1);

        const std::vector<std::size_t> open{2};
        const auto lit = RevealedGlyphs(field, "SHOWN", open);
        assert(lit.count() == 2 && lit[3 + 2] && lit[40 + 2]);  // SHOWN and SHORE have O at 2.

        const std::vector<std::size_t> every{0, 1, 2, 3, 4};
        assert(ChooseReveals(field, "SHOWN", noneRejected, every, 2, any).empty());
    }

    // One kind per terminal: the same form ID always draws the same kind, and over many
    // terminals the kinds follow the weights.
    {
        for (std::uint32_t id = 0; id < 1000; ++id) {
            assert(KindForTerminal(kSmileyWeights, id) == KindForTerminal(kSmileyWeights, id));
        }
        std::array<int, kSmileyKinds> seen{};
        for (std::uint32_t id = 0x0001A000; id < 0x0001A000 + 10000; ++id) {
            ++seen[static_cast<std::size_t>(KindForTerminal(kSmileyWeights, id))];
        }
        for (std::size_t kind = 0; kind < kSmileyKinds; ++kind) {
            const int expected = kSmileyWeights[kind] * 100;
            assert(seen[kind] > expected * 7 / 10 && seen[kind] < expected * 13 / 10);
        }
        SmileyWeights onlyAttempts{0, 0, 1, 0, 0};
        assert(KindForTerminal(onlyAttempts, 1234) == TokenKind::Attempts);
        assert(KindForTerminal(SmileyWeights{}, 1234) == TokenKind::Count);
    }

    // Log lines: short ones stay whole, long ones break at spaces, a long word is cut.
    {
        auto lines = WrapLog("2x Hacking XP", 14);
        assert(lines.size() == 1 && lines[0] == ">2x Hacking XP");
        lines = WrapLog("Password letters revealed.", 12);
        assert(lines.size() == 3 && lines[0] == ">Password" && lines[1] == ">letters" && lines[2] == ">revealed.");
        lines = WrapLog("Allowance replenished.", 12);
        assert(lines.size() == 2 && lines[0] == ">Allowance" && lines[1] == ">replenished.");
        lines = WrapLog("  ABCDEFGHIJKLMNOP  x ", 6);
        assert(lines.size() == 3 && lines[0] == ">ABCDEF" && lines[1] == ">GHIJKL" && lines[2] == ">MNOP x");
        assert(WrapLog("   ", 10).empty());
    }

    // Breathing brackets: bright at the start of a breath, dim halfway, never below low.
    assert(Breath(0) > 0.999f && Breath(2600) > 0.999f);
    assert(Breath(1300) < 0.56f && Breath(1300) > 0.549f);
    {
        RowStyles hint{};
        hint[0] = Style::Hint;
        const auto full = VertexColors(hint, green);
        const auto dim = VertexColors(hint, green, true, Look{kJunkScale, kRejectedScale, 0.5f});
        assert(std::fabs(dim[kAddressPrefix * 4].red - full[kAddressPrefix * 4].red * 0.5f) < 1e-6f);
        assert(dim[(kAddressPrefix + 1) * 4].green == full[(kAddressPrefix + 1) * 4].green);
    }

    // Tokens together: a smiley and the slot machine share a field, never touching, and both
    // still open a bracket of their own.
    {
        static_assert(IsTokenFrame(TokenKind::Lucky, "[777]") && IsTokenFrame(TokenKind::Lucky, "[409]"));
        static_assert(IsTokenFrame(TokenKind::Lucky, kSnakeEyesFrame));
        static_assert(!IsTokenFrame(TokenKind::Lucky, "[7A7]") && !IsTokenFrame(TokenKind::Lucky, "(777)"));
        static_assert(!IsTokenFrame(TokenKind::Lucky, "[7]7]") && !IsTokenFrame(TokenKind::Lucky, "[77]"));
        static_assert(IsTokenFrame(TokenKind::Duds, "{^-^}") && !IsTokenFrame(TokenKind::Duds, "{^_^}"));
        for (const char glyph : kReelGlyphs) {
            assert(!IsLetter(glyph) && std::string_view("()[]{}<>").find(glyph) == std::string_view::npos);
        }
        static_assert(StyleOf(TokenKind::Lucky) == Style::Lucky && StyleOf(TokenKind::Jackpot) == Style::Smiley);

        Snapshot field{};
        field.fill('#');
        Positions taken;
        std::size_t pick = 0;
        auto at = [&](std::size_t count) { return pick < count ? pick : count - 1; };
        const auto smiley = PlantToken(field, TokenKind::Duds, taken, at);
        assert(smiley.size() == 1 && smiley[0].start == 0 && taken.count() == LengthOf(TokenKind::Duds));
        const auto lucky = PlantToken(field, TokenKind::Lucky, taken, at);
        // Slots 0..4 hold the smiley and slot 5 is the gap, so the first free start is 6.
        assert(lucky.size() == 1 && lucky[0].start == 6);
        assert(std::string_view(field.data() + 6, LengthOf(TokenKind::Lucky)) == "[777]");
        Board rows{};
        for (std::size_t row = 0; row < kRows; ++row) rows[row] = RowOf(field, row);
        const auto hints = FindHints(rows, {}, kSlots);
        assert(hints[0] && hints[6]);
        std::vector<Token> both{smiley[0], lucky[0]};
        const auto glyphs = TokenGlyphs(both, {});
        assert(glyphs[4] == Style::Smiley && glyphs[5] == Style::Normal && glyphs[6] == Style::Lucky);

        // No room left: the second token is simply not planted.
        Snapshot tight{};
        tight.fill('A');
        std::string_view("##########").copy(tight.data(), 10);
        Positions crowded;
        assert(PlantToken(tight, TokenKind::Duds, crowded, at).size() == 1);
        assert(PlantToken(tight, TokenKind::Lucky, crowded, at).empty());
    }

    // The slot machine: present on a share of terminals by Luck, its payout fixed per terminal.
    {
        static_assert(LuckyChance(kLuckyChances, 7.99f) == 0 && LuckyChance(kLuckyChances, 8) == 35);
        static_assert(LuckyChance(kLuckyChances, 9.5f) == 55 && LuckyChance(kLuckyChances, 10) == 75);
        static_assert(LuckyChance(kLuckyChances, 12) == 75);
        int present = 0;
        std::array<int, kLuckyOutcomes> outcomes{};
        std::array<int, kAnomalyKinds + 1> anomalies{};
        for (std::uint32_t id = 0x00100000; id < 0x00100000 + 20000; ++id) {
            assert(LuckyForTerminal(55, id) == LuckyForTerminal(55, id));
            assert(!LuckyForTerminal(0, id) && LuckyForTerminal(100, id));
            if (LuckyForTerminal(55, id)) {
                ++present;
                ++outcomes[static_cast<std::size_t>(LuckyOutcomeForTerminal(kLuckyWeights, id))];
            }
            assert(AnomalyForTerminal(0, kAnomalyWeights, id) == Anomaly::None);
            assert(AnomalyForTerminal(100, AnomalyWeights{}, id) == Anomaly::None);
            ++anomalies[static_cast<std::size_t>(AnomalyForTerminal(25, kAnomalyWeights, id))];
        }
        assert(present > 20000 * 52 / 100 && present < 20000 * 58 / 100);
        for (std::size_t outcome = 0; outcome < kLuckyOutcomes; ++outcome) {
            const int expected = present * kLuckyWeights[outcome] / 100;
            assert(outcomes[outcome] > expected * 85 / 100 && outcomes[outcome] < expected * 115 / 100);
        }
        // A quarter with an anomaly, equally split across all Wild Wasteland anomaly kinds.
        assert(anomalies[0] > 20000 * 72 / 100 && anomalies[0] < 20000 * 78 / 100);
        const int expectedAnomaly = 5000 / static_cast<int>(kAnomalyKinds);
        for (std::size_t kind = 1; kind < anomalies.size(); ++kind) {
            assert(anomalies[kind] > expectedAnomaly * 85 / 100 && anomalies[kind] < expectedAnomaly * 115 / 100);
        }
        // Salts keep the choices apart: the smiley kind stays what v7 picked.
        assert(TerminalHash(1234, kSaltSmiley) != TerminalHash(1234, kSaltLucky));

        static_assert(LuckyColor({33, 231, 121}, kAmber, kLilac) == kGold);
        static_assert(LuckyColor(kAmber, kCyan, kLilac) == kCoral);
        RowStyles slot{};
        slot[0] = Style::Lucky;
        const auto gold = VertexColors(slot, green)[kAddressPrefix * 4];
        assert(gold.red == 1.0f && std::fabs(gold.green - 215.0f / 255.0f) < 1e-6f);

        // Token looks: Calm sits between the ink and the token's colour, Vanilla is the ink at
        // the junk's brightness, and Science brackets keep their colour in every look.
        slot[1] = Style::Hint;
        slot[2] = Style::Arcade;
        Look calm;
        calm.tokens = TokenLook::Calm;
        Look vanilla;
        vanilla.tokens = TokenLook::Vanilla;
        const auto contrastRow = VertexColors(slot, green);
        const auto calmRow = VertexColors(slot, green, true, calm);
        const auto vanillaRow = VertexColors(slot, green, true, vanilla);
        const auto ink = VertexColors(RowStyles{}, green)[kAddressPrefix * 4];
        const auto at = [](const RowVertexColors& row, std::size_t glyph) { return row[(kAddressPrefix + glyph) * 4]; };
        assert(at(calmRow, 0).red > ink.red && at(calmRow, 0).red < at(contrastRow, 0).red);
        assert(std::fabs(at(vanillaRow, 0).green - ink.green * kJunkScale) < 1e-6f);
        assert(std::fabs(at(vanillaRow, 2).red - ink.red * kJunkScale) < 1e-6f);
        assert(at(vanillaRow, 1).red == at(contrastRow, 1).red && at(calmRow, 1).red == at(contrastRow, 1).red);
        static_assert(IsTokenStyle(Style::Arcade) && IsTokenStyle(Style::Dirt) && !IsTokenStyle(Style::Hint) &&
                      !IsTokenStyle(Style::Reveal) && !IsTokenStyle(Style::Junk));
    }

    // Exploits: frames are valid tokens, tiers and minimums, risk rules, HASH facts, colours.
    {
        for (std::size_t kind = static_cast<std::size_t>(kFirstExploit); kind < static_cast<std::size_t>(kFirstExploit) + kExploitKinds; ++kind) {
            const auto token = static_cast<TokenKind>(kind);
            assert(IsExploit(token) && !IsSmiley(token) && !IsAnomalyToken(token));
            for (const auto frame : {FramesOf(token).rest, FramesOf(token).alt}) {
                assert(frame.size() == 5 && IsTokenFrame(token, frame) && HasClosingBracket(frame, 0));
                for (std::size_t index = 1; index + 1 < frame.size(); ++index) {
                    assert(!IsLetter(frame[index]) && std::string_view("()[]{}<>").find(frame[index]) == std::string_view::npos);
                }
            }
        }
        static_assert(StyleOf(TokenKind::Hash) == Style::Exploit && StyleOf(TokenKind::Peek) == Style::Exploit);
        static_assert(StyleOf(TokenKind::Overclock) == Style::ExploitRisk && StyleOf(TokenKind::ZeroDay) == Style::ExploitRisk);
        static_assert(!IsExploit(TokenKind::Lucky) && IsRisky(TokenKind::ZeroDay) && !IsRisky(TokenKind::Peek));

        const ExploitMinimums minimums;
        assert((ExploitWeightsFor(7.9f, kExploitTiers, minimums) == ExploitWeights{0, 0, 0, 0}));
        assert((ExploitWeightsFor(8, kExploitTiers, minimums) == ExploitWeights{55, 45, 0, 0}));
        assert((ExploitWeightsFor(9, kExploitTiers, minimums) == ExploitWeights{35, 35, 30, 0}));
        assert((ExploitWeightsFor(12, kExploitTiers, minimums) == ExploitWeights{25, 25, 25, 25}));
        assert(ExploitForTerminal(ExploitWeights{0, 0, 0, 0}, 77) == TokenKind::Count);
        std::array<int, kExploitKinds> drawn{};
        for (std::uint32_t id = 0x00200000; id < 0x00200000 + 20000; ++id) {
            const auto kind = ExploitForTerminal(kExploitTiers[2], id);
            assert(IsExploit(kind));
            ++drawn[static_cast<std::size_t>(kind) - static_cast<std::size_t>(kFirstExploit)];
        }
        for (const int count : drawn) assert(count > 5000 * 85 / 100 && count < 5000 * 115 / 100);
        assert(TerminalHash(99, kSaltExploit) != TerminalHash(99, kSaltSmiley));

        static_assert(!RiskArmed(1, 10, 3) && !RiskArmed(4, 2, 3) && RiskArmed(2, 3, 3));
        static_assert(OverclockBurn(4) == 2 && OverclockBurn(3) == 2 && OverclockBurn(2) == 1 && OverclockBurn(1) == 0);

        Snapshot field{};
        field.fill('.');
        const auto put = [&](std::size_t slot, std::string_view text) { text.copy(field.data() + slot, text.size()); };
        put(0, "#TOAST#");                        // Password, left column.
        put(30, "#TEASE#");                       // Same first half, more vowels, dupes.
        put(kRowsPerColumn * kCharsPerRow, "#GLASS#");  // Right column.
        assert(LiveWords(field, 5, {}) == 3);
        Positions rejected;
        rejected.set(31);
        assert(LiveWords(field, 5, rejected) == 2);

        static_assert(Upper('q') == 'Q');
        assert(HashValue(HashFact::Vowels, "TOAST", 1) == 2 && HashValue(HashFact::Vowels, "TEASE", 31) == 3);
        assert(HashValue(HashFact::FirstHalf, "TOAST", 1) == 1 && HashValue(HashFact::FirstHalf, "BLAST", 0) == 0);
        assert(HashValue(HashFact::Dupes, "TOAST", 1) == 1 && HashValue(HashFact::Dupes, "BLAKE", 1) == 0);
        assert(HashValue(HashFact::Column, "TOAST", 1) == 0);
        assert(HashValue(HashFact::Column, "BLAST", kRowsPerColumn * kCharsPerRow + 1) == 1);

        // Every fact picked must rule a live word out: here all four do something.
        std::array<int, kHashFacts> seen{};
        for (std::size_t pick = 0; pick < 4; ++pick) {
            const auto clue = ChooseHash(field, "TOAST", {}, [&](std::size_t count) { return pick % count; });
            assert(clue.fact != HashFact::Count);
            ++seen[static_cast<std::size_t>(clue.fact)];
        }
        // TEASE and GLASS both have dupes like TOAST; vowels, first half and column differ.
        assert(seen[static_cast<std::size_t>(HashFact::Dupes)] == 0);
        assert(seen[static_cast<std::size_t>(HashFact::Vowels)] && seen[static_cast<std::size_t>(HashFact::Column)]);
        // Rejected words do not count; with no word left to rule out any fact will do.
        Positions both;
        both.set(31);
        both.set(kRowsPerColumn * kCharsPerRow + 1);
        const auto any = ChooseHash(field, "TOAST", both, [](std::size_t count) { return count - 1; });
        assert(any.fact == HashFact::Column && any.value == 0);
        assert(ChooseHash(field, "GHOST", {}, [](std::size_t) { return std::size_t{0}; }).fact == HashFact::Count);

        // Colours: cyan and red on green; on amber the slot machine is coral, so risk moves.
        static_assert(ExploitColor({33, 231, 121}, kAmber, kGold) == kCyan);
        static_assert(ExploitRiskColor({33, 231, 121}, kAmber, kGold) == kRed);
        constexpr auto amberHint = HintColor(kAmber);
        constexpr auto amberLucky = LuckyColor(kAmber, amberHint, SmileyColor(kAmber, amberHint));
        static_assert(amberLucky == kCoral);
        static_assert(!(ExploitRiskColor(kAmber, amberHint, amberLucky) == kRed));
        static_assert(!(ExploitColor(kAmber, amberHint, amberLucky) == amberHint));
    }

    // Wild Wasteland tokens: lengths, frames, planting, crawling, eyes, UFO colour, sweep, ghost.
    {
        static_assert(LengthOf(TokenKind::Bug) == 5 && LengthOf(TokenKind::Eyes) == 5 && LengthOf(TokenKind::Ufo) == 5);
        static_assert(IsAnomalyToken(TokenKind::Bug) && !IsExploit(TokenKind::Bug) && !IsExploit(TokenKind::Ufo));
        static_assert(StyleOf(TokenKind::Bug) == Style::Bug && StyleOf(TokenKind::Eyes) == Style::Eyes &&
                      StyleOf(TokenKind::Ufo) == Style::Ufo);
        static_assert(AnomalyToken(Anomaly::Bug) == TokenKind::Bug && AnomalyToken(Anomaly::Ghost) == TokenKind::Count &&
                      AnomalyToken(Anomaly::Sarcastic) == TokenKind::Count);
        for (const auto frame : {FramesOf(TokenKind::Eyes).rest, FramesOf(TokenKind::Eyes).alt, kEyesUp, kEyesDown,
                                 kEyesStare, kEyesShut}) {
            assert(IsTokenFrame(TokenKind::Eyes, frame) && HasClosingBracket(frame, 0));
            for (std::size_t index = 1; index + 1 < frame.size(); ++index) assert(!IsLetter(frame[index]) && !IsBracket(frame[index]));
        }
        for (const auto frame : {FramesOf(TokenKind::Bug).rest, FramesOf(TokenKind::Bug).alt, kBugSquashed}) {
            assert(frame.size() == 5 && HasClosingBracket(frame, 0));
            for (std::size_t index = 1; index + 1 < frame.size(); ++index) assert(!IsLetter(frame[index]) && !IsBracket(frame[index]));
        }
        assert(!IsTokenFrame(TokenKind::Eyes, "(0_8)") && !IsTokenFrame(TokenKind::Bug, "<:8:"));
        assert(IsTokenFrame(TokenKind::Bug, "<;8;>") && !IsTokenFrame(TokenKind::Bug, kBugSquashed));

        // A five-glyph bug plants a glyph away from the slot machine, never over a bracket.
        Snapshot field{};
        field.fill('#');
        Positions taken;
        std::size_t pick = 0;
        auto at = [&](std::size_t count) { return pick < count ? pick : count - 1; };
        assert(PlantToken(field, TokenKind::Lucky, taken, at).size() == 1);
        field[6] = '(';  // A lone bracket: the bug must not cover it.
        const auto bug = PlantToken(field, TokenKind::Bug, taken, at);
        assert(bug.size() == 1 && bug[0].start == 7 && std::string_view(field.data() + 7, 5) == "<:8:>");
        assert(TokenGlyphs(bug, {})[11] == Style::Bug && TokenGlyphs(bug, {})[12] == Style::Normal);

        // Crawling: steps one or two along the row or straight up or down; the junk goes back byte for byte.
        Snapshot junk{};
        for (std::size_t slot = 0; slot < kSlots; ++slot) junk[slot] = "#$%^*_-+=|;:,./?"[slot % 16];
        auto crawled = junk;
        Token crawler{2 * kCharsPerRow + 4, TokenKind::Bug};
        std::string under(junk.data() + crawler.start, 5);
        std::string_view("<:8:>").copy(crawled.data() + crawler.start, 5);
        const auto bare = Uncover(crawled, crawler.start, under);
        assert(bare == junk);
        const auto spots = CrawlSpots(bare, crawler.start, TokenKind::Bug, {}, {});
        assert(spots.size() == 6);
        for (const auto spot : {crawler.start - 2, crawler.start - 1, crawler.start + 1, crawler.start + 2,
                                crawler.start - kCharsPerRow, crawler.start + kCharsPerRow}) {
            assert(std::find(spots.begin(), spots.end(), spot) != spots.end());
        }
        Positions avoid;
        avoid.set(crawler.start + 3);  // Under the cursor.
        assert(CrawlSpots(bare, crawler.start, TokenKind::Bug, {}, avoid).size() == 3);
        Positions apart;
        apart.set(crawler.start + 7);  // Another token: a step must stay a glyph away.
        assert(CrawlSpots(bare, crawler.start, TokenKind::Bug, apart, {}).size() == 5);
        // The top row of a column has no row above; the right column's first row is not below the left's last.
        assert(CrawlSpots(junk, 0, TokenKind::Bug, {}, {}).size() == 3);
        assert(CrawlSpots(junk, (kRowsPerColumn - 1) * kCharsPerRow, TokenKind::Bug, {}, {}).size() == 3);
        // A step never covers a bracket, so no bonus hides under the bug for a while.
        auto chained = bare;
        chained[crawler.start + 3] = '(';
        chained[crawler.start + 7] = ')';
        const auto blocked = CrawlSpots(chained, crawler.start, TokenKind::Bug, {}, {});
        assert(std::find(blocked.begin(), blocked.end(), crawler.start + 2) == blocked.end());
        auto moved = crawled;
        MoveToken(moved, crawler, under, crawler.start + 2, "<;8;>");
        assert(crawler.start == 2 * kCharsPerRow + 6 && std::string_view(moved.data() + crawler.start, 5) == "<;8;>");
        assert(Uncover(moved, crawler.start, under) == junk);
        MoveToken(moved, crawler, under, crawler.start + kCharsPerRow, "<:8:>");
        assert(Uncover(moved, crawler.start, under) == junk);

        // Burrowing: a slot's place on the screen and back; the gap between the columns is no slot.
        for (std::size_t slot = 0; slot < kSlots; ++slot) assert(SlotAt(SlotPoint(slot)) == slot);
        assert(SlotAt({static_cast<float>(kAddressPrefix + kCharsPerRow) + 0.6f, 3.0f}) == kSlots);
        assert(SlotAt({-1.0f, 0.0f}) == kSlots && SlotAt({3.0f, 17.0f}) == kSlots);
        Positions shunned;
        shunned.set(5 * kCharsPerRow + 6);
        const auto ways = EmergeSpots(junk, TokenKind::Bug, apart, shunned);
        assert(!ways.empty());
        for (const auto way : ways) {
            assert(way % kCharsPerRow + 5 <= kCharsPerRow);
            for (std::size_t glyph = 0; glyph < 5; ++glyph) assert(!shunned[way + glyph]);
        }
        const auto home = std::size_t{8 * kCharsPerRow + 2};
        const auto hereNow = SlotPoint(home, 5.0f);
        for (std::size_t seed = 0; seed < 20; ++seed) {
            auto roll = [seed](std::size_t count) { return (seed * 7919) % count; };
            const auto calm = ChooseBurrow(ways, home, TokenKind::Bug, false, hereNow, roll);
            const float nearBy = GridDistance(SlotPoint(calm, 5.0f), hereNow);
            assert(nearBy >= 3.0f && nearBy <= 9.0f);
            const GridPoint mouse = SlotPoint(home);
            const auto fled = ChooseBurrow(ways, home, TokenKind::Bug, true, mouse, roll);
            assert(GridDistance(SlotPoint(fled, 5.0f), mouse) >= 8.0f);
        }
        // Fleeing on foot: the step that takes it farthest from the cursor, or none.
        const auto origin = std::size_t{2 * kCharsPerRow + 4};  // Where the crawler started.
        const GridPoint left = SlotPoint(origin - 2);
        const auto flee = FleeStep(spots, origin, TokenKind::Bug, left);
        assert(flee == origin + 2);
        assert(FleeStep({}, origin, TokenKind::Bug, left) == origin);

        // Eyes: the quarter of the screen the cursor is in, split by the diagonals; a margin on them.
        assert(GazeToward(10, 1, Gaze::Left) == Gaze::Right && GazeToward(-10, 1, Gaze::Up) == Gaze::Left);
        assert(GazeToward(1, 10, Gaze::Right) == Gaze::Up && GazeToward(1, -10, Gaze::Left) == Gaze::Down);
        assert(GazeToward(10, 11, Gaze::Right) == Gaze::Right && GazeToward(11, 10, Gaze::Up) == Gaze::Up);
        assert(GazeToward(10, 13, Gaze::Right) == Gaze::Up && GazeToward(13, 10, Gaze::Down) == Gaze::Right);
        assert(GazeToward(0, 0, Gaze::Down) == Gaze::Down);
        assert(GazeFrame(Gaze::Left) == "(0_.)" && GazeFrame(Gaze::Right) == "(._0)" &&
               GazeFrame(Gaze::Up) == kEyesUp && GazeFrame(Gaze::Down) == kEyesDown);

        // The UFO's haul: rejected words, then half of what is left (rounded down), never the password.
        Snapshot loot{};
        loot.fill('#');
        const char* words[] = {"PASS", "DUDA", "DUDB", "DUDC", "DUDD", "REJE"};
        for (std::size_t word = 0; word < 6; ++word) std::string_view(words[word]).copy(loot.data() + word * kCharsPerRow, 4);
        Positions guessed;
        guessed.set(5 * kCharsPerRow);
        for (std::size_t seed = 0; seed < 10; ++seed) {
            auto roll = [seed](std::size_t count) { return (seed * 31 + 3) % count; };
            const auto stolen = StolenWords(loot, "PASS", 4, guessed, roll);
            assert(stolen.size() == 3 && stolen[0] == 5 * kCharsPerRow);
            assert(std::find(stolen.begin(), stolen.end(), std::size_t{0}) == stolen.end());
            assert(stolen[1] != stolen[2]);
        }
        auto dotted = loot;
        std::string_view("<^_^>").copy(dotted.data() + 6, 5);
        DotJunk(dotted, 0);
        assert(std::string_view(dotted.data(), kCharsPerRow) == "PASS........");
        assert(dotted[kCharsPerRow + 5] == '#');
        assert(!SweptPast(3, 0, 800) && SweptPast(3, 400, 800) && SweptPast(16, 800, 800));

        // The UFO's lights and the bug's dirt.
        const auto ufoToken = TokenGlyphs({{0, TokenKind::Ufo}}, {});
        assert(ufoToken[0] == Style::Ufo && ufoToken[1] == Style::UfoLight && ufoToken[2] == Style::Ufo &&
               ufoToken[3] == Style::UfoLight && ufoToken[4] == Style::Ufo);
        RowStyles lights{};
        lights[0] = Style::UfoLight;
        lights[1] = Style::Dirt;
        Look blink;
        blink.ufo = Rgb{0, 0, 255};
        blink.ufoLit = true;
        const auto lit = VertexColors(lights, Rgb{33, 231, 121}, true, blink);
        assert(lit[kAddressPrefix * 4].red == 1.0f && lit[kAddressPrefix * 4].green == 1.0f);
        blink.ufoLit = false;
        const auto unlit = VertexColors(lights, Rgb{33, 231, 121}, true, blink);
        assert(unlit[kAddressPrefix * 4].red == 0.0f && unlit[kAddressPrefix * 4].blue < 0.5f);
        const auto dirtColor = unlit[(kAddressPrefix + 1) * 4];
        const auto bugColor = BugColor(Rgb{33, 231, 121}, HintColor(Rgb{33, 231, 121}), LuckyColor(Rgb{33, 231, 121}, HintColor(Rgb{33, 231, 121}), SmileyColor(Rgb{33, 231, 121}, HintColor(Rgb{33, 231, 121}))));
        assert(std::fabs(dirtColor.green - bugColor.green * 0.75f / 255.0f) < 0.001f);

        // The UFO never melts into the ink, whatever the time.
        for (const Rgb ink : {Rgb{33, 231, 121}, kAmber, Rgb{255, 255, 255}, Rgb{80, 160, 255}, kRed, kLilac}) {
            Rgb last = UfoColor(0, ink);
            for (unsigned long long time = 0; time < 6000; time += 7) {
                const auto color = UfoColor(time, ink);
                assert(ColorDistanceSquared(color, ink) >= 150 * 150);
                assert(ColorDistanceSquared(color, last) < 40 * 40);  // Smooth: no jumps.
                last = color;
            }
            assert(!(NeonInk(ink, HintColor(ink)) == ink));
        }
        assert(HueOf(Hue(0.3f)) > 0.29f && HueOf(Hue(0.3f)) < 0.31f);
        RowStyles ufo{};
        ufo[0] = Style::Ufo;
        Look neon;
        neon.ufo = Rgb{255, 0, 0};
        assert(VertexColors(ufo, Rgb{33, 231, 121}, true, neon)[kAddressPrefix * 4].green == 0.0f);
        neon.glow = 1.0f;
        assert(VertexColors(ufo, Rgb{33, 231, 121}, true, neon)[0].green == 1.0f);

        // The sweep: down the column, a glowing trail, all rows new at the end.
        assert(!CascadeRow(0, 0, 800).newInk);
        assert(CascadeRow(0, 200, 800).newInk && !CascadeRow(10, 200, 800).newInk);
        assert(CascadeRow(kRowsPerColumn + 2, 200, 800).newInk == CascadeRow(2, 200, 800).newInk);
        for (std::size_t row = 0; row < kRows; ++row) {
            const auto done = CascadeRow(row, 800, 800);
            assert(done.newInk && done.glow == 0.0f);
        }

        // The ghost: dots for spaces; letters apart when a run is as long as the words.
        assert(GhostText("its cold", 5) == "ITS.COLD");
        assert(GhostText("GARY", 4) == "G.A.R.Y.");
        assert(GhostText("ITS COLD", 4) == "I.T.S..C.O.L.D.");
        Snapshot haunted{};
        haunted.fill('#');
        std::string_view("WORDS").copy(haunted.data() + 5, 5);     // Row 0, glyphs 5 to 9.
        std::string_view("(##)").copy(haunted.data() + 12, 4);     // Row 1, a chain.
        const auto ghostSpots = GhostSpots(haunted, "HELP", {}, 2);
        for (const auto spot : ghostSpots) {
            const auto row = spot / kCharsPerRow;
            assert(row != 2);
            assert(!(spot + 4 >= 5 && spot <= 10) || row != 0);   // Never touching the word.
            assert(row != 1 || spot % kCharsPerRow >= 4);         // Never on or inside the chain.
        }
        assert(std::find(ghostSpots.begin(), ghostSpots.end(), 3 * kCharsPerRow) != ghostSpots.end());
        assert(std::find(ghostSpots.begin(), ghostSpots.end(), std::size_t{11}) == ghostSpots.end());
        Positions token;
        token.set(3 * kCharsPerRow + 4);
        const auto apartSpots = GhostSpots(haunted, "HELP", token);
        assert(std::find(apartSpots.begin(), apartSpots.end(), 3 * kCharsPerRow) == apartSpots.end());
        assert(GhostSpots(haunted, "THIRTEEN.CHARS", {}).empty());
    }

    // Stock brackets: the cap per lock level, thinning by opening brackets.
    {
        const auto caps = ParseBracketCaps("5, 4,3-4,4-2,2-3", kBracketCaps);
        assert(caps[0].low == 5 && caps[0].high == 5 && caps[2].low == 3 && caps[2].high == 4);
        assert(caps[3].low == 2 && caps[3].high == 4 && caps[4].low == 2 && caps[4].high == 3);
        const auto partial = ParseBracketCaps("6", kBracketCaps);
        assert(partial[0].low == 6 && partial[1].low == 4 && partial[4].high == 3);
        assert(ParseBracketCaps("x", kBracketCaps)[2].low == 3);
        for (std::uint32_t form = 1; form < 300; ++form) {
            const auto cap = CapForTerminal(kBracketCaps, 4, form);
            assert(cap >= 2 && cap <= 3 && cap == CapForTerminal(kBracketCaps, 4, form));
            assert(CapForTerminal(kBracketCaps, 0, form) == 4 && CapForTerminal(kBracketCaps, 9, form) <= 3);
        }

        Snapshot field{};
        field.fill('#');
        std::string_view("((.)[..]<>.{").copy(field.data(), kCharsPerRow);          // 4 openings, one { alone.
        std::string_view("(.WORD).[[]]").copy(field.data() + kCharsPerRow, kCharsPerRow);  // ( cut by the word, [[ ]] two.
        assert(StockOpenings(field).size() == 6);
        std::mt19937 engine(7);
        const auto random = [&](std::size_t count) { return std::uniform_int_distribution<std::size_t>(0, count - 1)(engine); };
        for (int round = 0; round < 50; ++round) {
            auto thinned = field;
            assert(ThinBrackets(thinned, 3, random) == 3);
            assert(StockOpenings(thinned).size() == 3);
            for (std::size_t slot = 0; slot < kSlots; ++slot) {
                if (thinned[slot] == field[slot]) continue;
                assert(std::string_view("([{<").find(field[slot]) != std::string_view::npos);
                assert(!IsBracket(thinned[slot]) && !IsLetter(thinned[slot]));
            }
        }
        auto untouched = field;
        assert(ThinBrackets(untouched, 6, random) == 0 && untouched == field);
    }

    // The watching eyes' moods.
    {
        assert(ClassOf("TABLE", "TABLE") == WordClass::Password);
        assert(ClassOf("CABLE", "TABLE") == WordClass::Close && ClassOf("TABOO", "TABLE") == WordClass::Close && ClassOf("TALES", "TABLE") == WordClass::Other);
        assert(ClassOf("CRUMB", "TABLE") == WordClass::Other);
        EyesTables tables;
        assert(HonestChance(tables, 7.9f) == 0 && HonestChance(tables, 8) == 10 && HonestChance(tables, 10) == 30);
        std::array<int, 4> counts{};
        for (std::uint32_t form = 1; form <= 4000; ++form) {
            const auto mood = MoodForTerminal("TABLE", "TABLE", tables, 0, form);
            assert(mood == MoodForTerminal("table", "TABLE", tables, 0, form));
            ++counts[static_cast<std::size_t>(mood)];
        }
        assert(counts[0] > 2200 && counts[0] < 2600 && counts[2] > 280 && counts[2] < 520 && counts[3] == 0);
        tables.honestByLuck = {100, 100, 100};
        for (std::uint32_t form = 1; form <= 200; ++form) {
            assert(MoodForTerminal("CRUMB", "TABLE", tables, HonestChance(tables, 9), form) == EyesMood::Squint);
            assert(MoodForTerminal("CABLE", "TABLE", tables, 100, form) == EyesMood::Doubt);
        }
        EyesTables silent;
        silent.byClass[2] = {0, 0, 0};
        assert(MoodForTerminal("CRUMB", "TABLE", silent, 0, 5) == EyesMood::None);

        assert(MoodFrame(EyesMood::Happy, 5000, false) == kEyesHappy);
        assert(MoodFrame(EyesMood::Doubt, 0, false) == kEyesDoubt && MoodFrame(EyesMood::Doubt, 950, false) == kEyesDoubtOther);
        assert(MoodFrame(EyesMood::Squint, 100, true) == kEyesSquint);
        assert(MoodFrame(EyesMood::Squint, 800, false) == kEyesPeek && MoodFrame(EyesMood::Squint, 800, true) == kEyesPeekLeft);
        assert(MoodFrame(EyesMood::Squint, 2000, true) == kEyesSquint && MoodFrame(EyesMood::None, 0, false).empty());
        assert(!NervousFrame(0).empty() && NervousFrame(0) != NervousFrame(250) && NervousFrame(1000).empty());

        // Every eyes frame is a frame of the token, as long, and pairs no inner glyph.
        Snapshot ground{};
        ground.fill('#');
        ground[11] = ')';
        for (const auto frame : kEyesExtraFrames) {
            assert(IsTokenFrame(TokenKind::Eyes, frame));
            assert(CanPlaceToken(ground, 0, 2, frame));
            for (std::size_t glyph = 1; glyph + 1 < frame.size(); ++glyph) assert(!IsLetter(frame[glyph]) && !IsBracket(frame[glyph]));
        }
    }

    // Experience: bonuses add up and stop at the cap.
    assert(BonusXp(50, 0.0f, 3.0f) == 0 && BonusXp(50, 1.0f, 3.0f) == 50);
    assert(BonusXp(50, 3.5f, 3.0f) == 150 && BonusXp(75, 2.5f, 3.0f) == 188);
    assert(BonusXp(50, 2.0f, 0.0f) == 0 && BonusXp(0, 2.0f, 3.0f) == 0);

    // The eyes hold a look a moment before changing it; reactions come at once.
    {
        FrameSettle settle;
        assert(Settle(settle, kEyesUp, 0, false) == kEyesUp);
        assert(Settle(settle, kEyesDown, 10, false) == kEyesUp);
        assert(Settle(settle, kEyesUp, 50, false) == kEyesUp);           // Back before it settled.
        assert(Settle(settle, kEyesDown, 60, false) == kEyesUp);
        assert(Settle(settle, kEyesDown, 60 + kEyesSettleMs - 1, false) == kEyesUp);
        assert(Settle(settle, kEyesDown, 60 + kEyesSettleMs, false) == kEyesDown);
        assert(Settle(settle, kEyesWince, 300, true) == kEyesWince);
        assert(IsMoodFrame(kEyesHappy) && IsMoodFrame(kEyesPeekLeft) && !IsMoodFrame(kEyesUp) && kEyesMoodHoldMs > kEyesThinkMs);
    }

    // The arcade tokens (one per game, independent of Wild Wasteland) and the anomalies.
    {
        static_assert(IsArcadeToken(TokenKind::Pong) && !IsAnomalyToken(TokenKind::Pong) && StyleOf(TokenKind::Pong) == Style::Arcade);
        static_assert(IsArcadeToken(TokenKind::Decrypt) && StyleOf(TokenKind::Decrypt) == Style::Arcade);
        static_assert(IsArcadeToken(TokenKind::SectorZero) && StyleOf(TokenKind::SectorZero) == Style::Arcade);
        static_assert(IsArcadeToken(TokenKind::Lucky21) && StyleOf(TokenKind::Lucky21) == Style::Arcade);
        static_assert(IsArcadeToken(TokenKind::FeralHorde) && StyleOf(TokenKind::FeralHorde) == Style::Arcade);
        static_assert(AnomalyToken(Anomaly::Matrix) == TokenKind::Count);
        static_assert(ArcadeToken(ArcadeGame::Pong) == TokenKind::Pong);
        static_assert(ArcadeToken(ArcadeGame::Decrypt) == TokenKind::Decrypt);
        static_assert(ArcadeToken(ArcadeGame::SectorZero) == TokenKind::SectorZero);
        static_assert(ArcadeToken(ArcadeGame::Lucky21) == TokenKind::Lucky21);
        static_assert(ArcadeToken(ArcadeGame::FeralHorde) == TokenKind::FeralHorde);
        for (const auto kind : {TokenKind::Pong, TokenKind::Decrypt, TokenKind::SectorZero, TokenKind::Lucky21, TokenKind::FeralHorde, TokenKind::Helios, TokenKind::Bankshot}) {
            for (const auto frame : {FramesOf(kind).rest, FramesOf(kind).alt}) {
                assert(HasClosingBracket(frame, 0));
                assert(IsTokenFrame(kind,frame));
                for (std::size_t glyph = 1; glyph + 1 < frame.size(); ++glyph) {
                    if (kind == TokenKind::Bankshot && glyph == 2) assert(frame[glyph] == '>');
                    else assert(!IsLetter(frame[glyph]) && !IsBracket(frame[glyph]));
                }
            }
        }
        // Each terminal keeps its game; all games come up; weight 0 never picks a game.
        std::array<int, kArcadeGames> seen{};
        int chanceHits = 0;
        for (std::uint32_t formId = 1; formId <= 500; ++formId) {
            const auto game = ArcadeGameForTerminal(kArcadeWeights, formId);
            assert(game == ArcadeGameForTerminal(kArcadeWeights, formId));
            ++seen[static_cast<std::size_t>(game)];
            assert(ArcadeGameForTerminal(ArcadeWeights{0, 0, 0, 0, 1}, formId) == ArcadeGame::FeralHorde);
            assert(ArcadeGameForTerminal(ArcadeWeights{0, 0, 0, 1, 0}, formId) == ArcadeGame::Lucky21);
            assert(ArcadeGameForTerminal(ArcadeWeights{0, 0, 1, 0, 0}, formId) == ArcadeGame::SectorZero);
            assert(ArcadeGameForTerminal(ArcadeWeights{1, 0, 0, 0, 0}, formId) == ArcadeGame::Pong);
            assert(ArcadeForTerminal(100, formId));
            assert(!ArcadeForTerminal(0, formId));
            if (ArcadeForTerminal(25, formId)) ++chanceHits;
        }
        assert(chanceHits > 85 && chanceHits < 165);
        for (int count : seen) assert(count > 500 / int(kArcadeGames) - 35 && count < 500 / int(kArcadeGames) + 35);
        TestSectorZero();
        TestArcadeGraphics();
        TestSectorArt();
        TestArcadeFeedback();
        TestLucky21();
        TestFeralHorde();
        TestCircuits();
    }

    // Whole-screen shows: lines map to the screen and back, the Matrix writes WAKE UP / NEO and
    // gives the field back.
    {
        std::array<std::string, kRows> lines;
        for (std::size_t row = 0; row < kRows; ++row) {
            lines[row] = "0xF" + std::to_string(100 + row) + " " + "ABCD!@#$%^*_";
            assert(lines[row].size() == kLineWidth);
        }
        const auto field = ScreenOfLines(lines);
        for (std::size_t row = 0; row < kRows; ++row) assert(ScreenLine(field, row) == lines[row]);
        assert(ScreenStyles(field, 0)[0] == Style::Junk && ScreenStyles(field, 0)[kAddressPrefix] == Style::Normal);

        const auto mask = MatrixLetters();
        std::size_t cells = 0;
        for (const bool cell : mask) cells += cell;
        assert(cells > 60);
        for (std::size_t y = 0; y < kScreenHeight; ++y) {
            // No letter crosses the gap between the columns.
            assert(!(mask[y * kScreenWidth + kLineWidth - 1] && mask[y * kScreenWidth + kLineWidth]));
        }
        unsigned seed = 7;
        const auto random = [&](std::size_t count) {
            seed = seed * 1103515245u + 12345u;
            return static_cast<std::size_t>((seed >> 8) % count);
        };
        auto matrix = StartMatrix(field, random);
        assert(MatrixFrame(matrix, 0, random).glyphs[0] != 0);
        Screen held;
        for (unsigned time = 0; time <= kMatrixWashMs - 100; time += 50) held = MatrixFrame(matrix, time, random);
        for (std::size_t cell = 0; cell < kScreenCells; ++cell) {
            assert((held.styles[cell] == Style::Letter) == mask[cell]);
            assert(held.glyphs[cell] != ' ');
        }
        const auto washed = MatrixFrame(matrix, kMatrixMs, random);
        for (std::size_t row = 0; row < kRows; ++row) assert(ScreenLine(washed, row) == lines[row]);
        assert(MatrixEnd(matrix) == kMatrixMs);

        // A click mid-rain washes the field back within half a second; a second click changes nothing.
        auto clicked = StartMatrix(field, random);
        for (unsigned time = 0; time <= 3000; time += 50) MatrixFrame(clicked, time, random);
        QuitMatrix(clicked, 3000);
        QuitMatrix(clicked, 3100);
        assert(clicked.quit && MatrixEnd(clicked) == 3000 + kMatrixWashTimeMs / kMatrixQuickWash);
        assert(MatrixEnd(clicked) <= 3500);
        Screen quick;
        for (unsigned time = 3000; time <= MatrixEnd(clicked); time += 25) quick = MatrixFrame(clicked, time, random);
        for (std::size_t row = 0; row < kRows; ++row) assert(ScreenLine(quick, row) == lines[row]);
        // During the wash no new drop falls on the washed rows.
        for (unsigned time = 3000; time <= MatrixEnd(clicked) + 2000; time += 100) {
            const auto frame = MatrixFrame(clicked, MatrixEnd(clicked) + time, random);
            for (std::size_t row = 0; row < kRows; ++row) assert(ScreenLine(frame, row) == lines[row]);
        }
    }

    // Relative movement must not build up a dead zone beyond an edge.
    {
        constexpr arcade::Bounds limits{5, 25, 595, 395};
        arcade::Pointer pointer{};
        pointer.aim = {300, 200};
        pointer.Move({-1000, 0}, 1, limits);
        pointer.Move({-1000, 20}, 1, limits);
        assert(pointer.aim.x == 5 && pointer.aim.y == 220);
        pointer.Move({1, 0}, 1, limits);
        assert(pointer.aim.x == 6);
        pointer.Move({1000, -1000}, 1, limits);
        pointer.Move({-1, 1}, 1, limits);
        assert(pointer.aim.x == 594 && pointer.aim.y == 26);
        pointer.Move({0, 1000}, 1, limits);
        pointer.Move({0, -1}, 1, limits);
        assert(pointer.aim.y == 394);
        pointer.Screen({600, 600}, 0.5f, limits);
        pointer.Screen({598, 596}, 0.5f, limits);
        assert(pointer.aim.x == 593 && pointer.aim.y == 392);
        pointer.baseline = false;
        pointer.Screen({0, 0}, 1, limits);
        assert(pointer.aim.x == 593 && pointer.aim.y == 392);

        arcade::RoundClock clock{0, 1000, false};
        assert(!clock.Advance(10, true) && clock.Advance(26, true));
        assert(!clock.Advance(42, false) && !clock.Advance(5000, true));
        assert(clock.now == 1016 && clock.Advance(5008, true) && clock.now == 1024);
        assert(!clock.Advance(6000, true) && clock.now == 1024);
        auto game = decrypt::Start(1000, {}, decrypt::SkillFor(2));
        const float x = game.coreX, y = game.coreY;
        decrypt::Step(game, 1016, -30, 400, [](std::size_t) { return std::size_t{0}; });
        assert(game.coreX < x && game.coreY > y);
    }

    // Pong on its own layer: pixel court, skills by lock level, a follower wins, a statue loses.
    {
        for (std::size_t level = 1; level < pong::kLevels; ++level) {
            const auto& easier = pong::kSkills[level - 1];
            const auto& harder = pong::kSkills[level];
            assert(harder.crossSeconds < easier.crossSeconds && harder.cpuSpeed > easier.cpuSpeed);
            assert(harder.aimError < easier.aimError && harder.reactMs < easier.reactMs);
        }
        assert(pong::SkillFor(-3).crossSeconds == pong::kSkills[0].crossSeconds);
        assert(pong::SkillFor(9).crossSeconds == pong::kSkills[4].crossSeconds);
        const auto court = pong::CourtOf(665.0f, 476.0f);
        assert(court.ball == 14.0f && court.paddleHeight > 3 * court.ball && court.YouFace() < court.CpuFace());
        // Straight to the face without a bounce, and back off a wall.
        assert(std::fabs(pong::PredictY(court, 100, 200, 300, 0, 400) - 200) < 0.01f);
        const float bounced = pong::PredictY(court, 100, court.Top() + 10, 100, -100, 300);
        assert(std::fabs(bounced - (court.Top() + 190)) < 0.01f);
        for (int trial = 0; trial < 50; ++trial) {
            const float y = pong::PredictY(court, 0, 240, 500, 1800.0f * static_cast<float>(trial - 25), 600);
            assert(y >= court.Top() - 0.01f && y <= court.Bottom() + 0.01f);
        }

        unsigned seed = 11;
        const auto random = [&](std::size_t count) {
            seed = seed * 1103515245u + 12345u;
            return static_cast<std::size_t>((seed >> 8) % count);
        };
        for (const bool follow : {true, false}) {
            auto game = pong::Start(0, court, pong::SkillFor(follow ? 0 : 4), 3);
            unsigned now = 0;
            int hits = 0;
            bool scored = false;
            while (!pong::Finished(game) && now < 3600000) {
                now += 16;
                const auto event = pong::Step(game, now, follow ? game.ballY : 5.0f, random);
                hits += event == pong::Event::Hit;
                scored = scored || event == pong::Event::PointYou || event == pong::Event::PointCpu;
                assert(game.ballY >= court.Top() - 0.01f && game.ballY <= court.Bottom() + 0.01f);
                const auto scene = pong::View(game, "YOU WIN.", "GAME OVER.", random);
                if (scene.ball.on) assert(scene.ball.x >= -2 * court.ball && scene.ball.x <= court.width + 2 * court.ball);
                assert(scene.you.y - court.paddleHeight / 2 >= court.wall - 0.01f);
                assert(scene.cpu.y + court.paddleHeight / 2 <= court.height - court.wall + 0.01f);
                for (const auto& dot : scene.trail) assert(!dot.on || (dot.alpha > 0 && dot.alpha <= 1 && dot.glyph));
                if (game.winner) assert(scene.banner.size() == (game.winner == 1 ? 8u : 10u) && !scene.ball.on);
            }
            assert(scored && game.winner == (follow ? 1 : 2) && (!follow || hits > 0));
            assert(pong::Step(game, now + 16, 100.0f, random) == pong::Event::None);
            // The win's banner decodes to its text.
            game.now = game.overAt + 1500;
            if (follow) assert(pong::View(game, "YOU WIN.", "GAME OVER.", random).banner == "YOU WIN.");
            // The arcade pool holds the whole court (or the connect transition after a win).
            const auto frame = pong::Draw(game, pong::View(game, "YOU WIN.", "GAME OVER.", random));
            std::size_t boxes = 0;
            for (const auto& box : frame.boxes) boxes += box.on;
            if (follow) assert(boxes == 22 && frame.labels[0].text == "YOU WIN." && frame.front[0].text == "CONNECTING...");
            else assert(boxes >= 2 * 20 + pong::kNet + 2 && boxes < arcade::kBoxes && frame.labels[0].text.size() == 1);
        }
        // Fullscreen: a court of the field's proportions, rails beside it, the pause hint, and the
        // pool never full during a rally (every frame of a long bot game).
        {
            const auto fit = arcade::FitField(920.0f, 630.0f);
            assert(fit.width == 880.0f && fit.height == 630.0f && fit.x == 20.0f && fit.y == 0.0f);
            const auto big = pong::CourtOf(fit.width, fit.height);
            auto game = pong::Start(0, big, pong::SkillFor(2), 3);
            const pong::Chrome chrome{true, "[P] PAUSE", fit.x};
            unsigned now = 0;
            bool hinted = false;
            while (!pong::Finished(game) && now < 600000) {
                now += 16;
                pong::Step(game, now, game.ballY, random);
                const auto frame = pong::Draw(game, pong::View(game, "YOU WIN.", "GAME OVER.", random), chrome);
                std::size_t boxes = 0, beams = 0;
                for (const auto& box : frame.boxes) boxes += box.on;
                for (const auto& beam : frame.beams) beams += beam.on && std::isfinite(beam.angle) && beam.length > 0;
                assert(boxes < arcade::kBoxes && beams < arcade::kBeams);
                for (const auto& glyph : frame.front) hinted = hinted || glyph.text == "[P] PAUSE";
            }
            assert(hinted && game.winner);
        }
    }

    // Decryption under fire: fixed length, skills by lock level, a statue in the middle breaks its
    // shields, a perfect dodger (never hit) decrypts; the pool always holds the frame.
    {
        for (std::size_t level = 1; level < decrypt::kLevels; ++level) {
            const auto& easier = decrypt::kSkills[level - 1];
            const auto& harder = decrypt::kSkills[level];
            assert(harder.durationMs > easier.durationMs);
            assert(harder.crossSeconds < easier.crossSeconds && harder.spawnMs < easier.spawnMs);
            assert(harder.hexRounds >= easier.hexRounds && (!easier.splitMissiles || harder.splitMissiles));
            assert(harder.specialMs < easier.specialMs && harder.warnMs < easier.warnMs && harder.gapLines < easier.gapLines);
            assert(harder.shards >= easier.shards && harder.missileTurn > easier.missileTurn);
            for (std::size_t kind = 0; kind < decrypt::kSpecialKinds; ++kind) assert(easier.weights[kind] == 0 || harder.weights[kind] > 0);
        }
        // Lines: clipped to a box, and distances to them.
        {
            float from = 0, to = 0;
            assert(arcade::ClipLine(50, 50, 0.0f, 0, 0, 100, 100, from, to) && from == -50 && to == 50);
            assert(arcade::ClipLine(50, 50, decrypt::kPi / 4, 0, 0, 100, 100, from, to) && std::fabs(to - from - 141.42f) < 0.1f);
            assert(!arcade::ClipLine(50, 150, 0.0f, 0, 0, 100, 100, from, to));
            assert(std::fabs(arcade::LineDistance(3, 4, 0, 0, 0.0f) - 4) < 1e-4f && arcade::LineDistance(5, 5, 0, 0, decrypt::kPi / 4) < 1e-4f);
        }
        assert(decrypt::SkillFor(-1).spawnMs == decrypt::kSkills[0].spawnMs && decrypt::SkillFor(7).spawnMs == decrypt::kSkills[4].spawnMs);
        assert(decrypt::WithPercent("DECRYPTING: %d%", 42) == "DECRYPTING: 42%");
        assert(decrypt::Touches(10, 10, 3, 14, 10, 4, 4) && !decrypt::Touches(10, 10, 3, 20, 10, 4, 4));
        const auto court = decrypt::CourtOf(665.0f, 476.0f, 17.0f, 17.5f);
        assert(court.line == 28.0f && court.Top() > court.Hud());
        // A bomb's ring leaves gaps half again wider than the core from half the keep distance out.
        for (const auto& skill : decrypt::kSkills) {
            const float gap = 2 * decrypt::kPi * court.line * decrypt::kKeepLines / 2 / static_cast<float>(skill.shards) - court.Shard();
            assert(gap > court.Radius() * 2 * 1.5f);
        }
        // A split missile's fan, too, as it leaves (the closest it splits).
        {
            const float gap = 2 * court.line * decrypt::kSplitKeepLines * std::sin(decrypt::kSplitSpread / 2) - court.Shard();
            assert(gap > court.Radius() * 2 * 1.5f);
        }
        // A sweep turns from its start to its stop and burns only on its side of the pivot.
        {
            decrypt::Laser sweep{true, 0, 100, 0.0f, 10, 0, 1000, true, 1.0f, 1000, true};
            assert(decrypt::AngleAt(sweep, 500) == 0.0f && std::fabs(decrypt::AngleAt(sweep, 1500) - 0.5f) < 1e-4f);
            assert(std::fabs(decrypt::AngleAt(sweep, 9000) - 1.0f) < 1e-4f);
            assert(decrypt::Burns(sweep, 1000, 50, 100, 2) && !decrypt::Burns(sweep, 1000, -50, 100, 2));
            assert(!decrypt::Burns(sweep, 900, 50, 100, 2) && !decrypt::Burns(sweep, 2100, 50, 100, 2));
        }

        unsigned seed = 5;
        const auto random = [&](std::size_t count) {
            seed = seed * 1103515245u + 12345u;
            return static_cast<std::size_t>((seed >> 8) % count);
        };
        int bombs = 0, missiles = 0, hexes = 0, slanted = 0, sweeps = 0, splits = 0, rearmed = 0;
        int run = 0;
        for (const bool statue : {true, false, false, false, false, false}) {
            // Dodgers: Average, Average, Hard, Very Hard, Very Hard.
            const int level = statue ? 4 : run < 3 ? 2 + (run > 1) : 4;
            if (!statue) ++run;
            auto game = decrypt::Start(1000, court, decrypt::SkillFor(level));
            unsigned now = 1000;
            int fired = 0;
            while (!decrypt::Finished(game) && now < 120000) {
                now += 16;
                // New bombs land and hexagons stand far from the core; missiles home only so long.
                for (const auto& bomb : game.bombs) {
                    if (bomb.on && bomb.launchAt == game.now) {
                        ++bombs;
                        assert(std::hypot(bomb.x - game.coreX, bomb.y - game.coreY) >= court.line * decrypt::kKeepLines * 0.99f);
                    }
                }
                for (const auto& hex : game.hexes) {
                    rearmed += hex.on && hex.warnAt == game.now && hex.rounds < game.skill.hexRounds;
                    if (hex.on && hex.warnAt == game.now && hex.rounds == game.skill.hexRounds) {
                        ++hexes;
                        assert(std::hypot(hex.x - game.coreX, hex.y - game.coreY) >= court.line * decrypt::kKeepLines * 0.99f);
                    }
                }
                for (const auto& packet : game.packets) {
                    if (packet.on && packet.kind == decrypt::Kind::Missile) {
                        missiles += packet.born == game.now;
                        assert(packet.homeUntil - packet.born == decrypt::kMissileHomeMs);
                        assert(packet.splits == game.skill.splitMissiles || static_cast<int>(game.now - packet.homeUntil) >= 0);
                    }
                    // Shards not where a bomb burst are a missile's fan.
                    if (packet.on && packet.kind == decrypt::Kind::Shard && packet.born == game.now &&
                        std::none_of(game.bombs.begin(), game.bombs.end(), [&](const decrypt::Bomb& bomb) {
                            return bomb.x == packet.x && bomb.y == packet.y;
                        })) {
                        assert(game.skill.splitMissiles);
                        ++splits;
                    }
                }
                for (const auto& laser : game.lasers) {
                    const bool fresh = laser.on && laser.warnAt == game.now;
                    slanted += fresh && laser.turn == 0.0f && laser.angle != 0.0f && laser.angle != decrypt::kPi / 2;
                    if (fresh && laser.turn != 0.0f) {
                        ++sweeps;
                        assert(laser.ray && std::hypot(laser.x - game.coreX, laser.y - game.coreY) >= court.line * decrypt::kSweepKeepLines * 0.99f);
                    }
                }
                // The dodger cannot be hit: it stays untouchable (a test-only stand-in for skill).
                if (!statue) game.safeUntil = now + 1000;
                const auto event = decrypt::Step(game, now, statue ? game.coreX : game.coreX + 3, game.coreY, random);
                fired += event == decrypt::Event::Fire;
                assert(game.coreY >= court.Top() && game.coreY <= court.height && game.shields >= 0);
                assert(decrypt::Percent(game) >= 0 && decrypt::Percent(game) <= 100);
                const auto frame = decrypt::View(game, "DECRYPTING: %d%", "ACCESS GRANTED.", "DECRYPTION FAILED.", random);
                // The pool keeps room: never the last slot, and every live packet has its box.
                std::size_t boxes = 0, beams = 0, bodies = 0, live = 0;
                for (const auto& box : frame.boxes) {
                    boxes += box.on;
                    bodies += box.on && box.depth == decrypt::depth::packet;
                }
                for (const auto& beam : frame.beams) {
                    beams += beam.on;
                    bodies += beam.on && beam.depth == decrypt::depth::packet && beam.thick == court.line * 0.3f;
                }
                for (const auto& packet : game.packets) live += packet.on;
                assert(boxes < arcade::kBoxes && beams < arcade::kBeams && (game.winner == 1 || bodies == live));
                for (const auto& box : frame.boxes) assert(!box.on || (box.width >= 0 && box.height >= 0 && box.alpha <= 1));
                for (const auto& beam : frame.beams) {
                    assert(!beam.on || (beam.length > 0 && beam.thick > 0 && beam.alpha <= 1 && std::isfinite(beam.angle)));
                }
                if (!game.winner || game.winner == 1) assert(frame.front[1].text == decrypt::kCore || frame.front[1].on == false);
                if (game.winner) assert(frame.labels[0].on);
            }
            assert(game.winner == (statue ? 2 : 1) && (statue || fired > 0));
            if (!statue) assert(game.overAt - game.start - game.skill.durationMs < 16 && decrypt::Percent(game) == 100);
            assert(decrypt::Step(game, now + 16, 100.0f, 100.0f, random) == decrypt::Event::None);
        }
        // The dodger runs see every kind of fire.
        assert(bombs > 0 && missiles > 0 && hexes > 0 && slanted > 0 && sweeps > 0 && rearmed > 0);

        // A missile done homing splits into a fan of three shards when far from the core, and flies
        // on whole when near.
        for (const bool far : {true, false}) {
            auto game = decrypt::Start(1000, court, decrypt::SkillFor(4));
            game.packets[0] = {true, decrypt::Kind::Missile, game.coreX + court.line * (far ? 6.0f : 2.0f), game.coreY, 10, 10,
                               -50.0f, 0.0f, 1000, 1016, true};
            decrypt::Step(game, 1016, game.coreX, game.coreY, random);
            int shards = 0, whole = 0;
            for (const auto& packet : game.packets) {
                shards += packet.on && packet.kind == decrypt::Kind::Shard;
                whole += packet.on && packet.kind == decrypt::Kind::Missile && !packet.splits;
            }
            assert(far ? shards == 3 && whole == 0 : shards == 0 && whole == 1);
        }

        // The worst screen, fullscreen: every packet, laser, hexagon, bomb and blast at once. The
        // play's pieces all fit and the dressing gives way before the pool's last slot.
        {
            const auto fit = arcade::FitField(920.0f, 630.0f);
            const auto big = decrypt::CourtOf(fit.width, fit.height, 17.0f, 17.5f);
            auto game = decrypt::Start(1000, big, decrypt::SkillFor(4));
            game.now = 9000;
            game.coreX = big.width / 2;
            game.coreY = big.height / 2;
            for (std::size_t i = 0; i < decrypt::kPackets; ++i) {
                const auto kind = i % 9 == 0 ? decrypt::Kind::Missile : i % 3 == 0 ? decrypt::Kind::Shard : decrypt::Kind::Block;
                const float size = kind == decrypt::Kind::Shard ? big.Shard() : big.Packet();
                game.packets[i] = {true, kind, 30.0f + 13.0f * static_cast<float>(i), 60.0f + 8.0f * static_cast<float>(i % 60),
                                   size, i % 4 == 1 ? big.line * 2.4f : size, 120.0f, -40.0f, 8990, 9200, true};
            }
            for (std::size_t i = 0; i < decrypt::kLasers; ++i) {
                const bool fired = i % 2 == 1;
                game.lasers[i] = {true, 200.0f + 40.0f * static_cast<float>(i), 300.0f, 0.3f * static_cast<float>(i), big.line * 0.8f,
                                  8000, fired ? 8950u : 9100u, fired, i == 3 || i == 4 ? 1.0f : 0.0f,
                                  i == 3 || i == 4 ? decrypt::kSweepMs : decrypt::kFireMs, i == 3 || i == 4};
            }
            for (auto& hex : game.hexes) hex = {true, 300.0f, 400.0f, 0.2f, 8800, 9100, 2};
            for (auto& bomb : game.bombs) bomb = {true, 0.0f, 0.0f, 500.0f, 300.0f, 0.4f, 8000, 8550, 9200};
            for (std::size_t i = 0; i < decrypt::kBlasts; ++i) decrypt::AddBlast(game, 100.0f * static_cast<float>(i + 1), 200.0f, 90.0f);
            game.hitAt = 8990;
            const decrypt::Chrome chrome{true, "[P] PAUSE", fit.x};
            const auto frame = decrypt::View(game, "DECRYPTING: %d%", "ACCESS GRANTED.", "DECRYPTION FAILED.", random, chrome);
            std::size_t boxes = 0, beams = 0, bodies = 0, back = 0;
            for (const auto& box : frame.boxes) {
                boxes += box.on;
                bodies += box.on && box.depth == decrypt::depth::packet;
            }
            for (const auto& beam : frame.beams) {
                beams += beam.on;
                bodies += beam.on && beam.depth == decrypt::depth::packet && beam.thick == big.line * 0.3f;
            }
            for (const auto& glyph : frame.back) back += glyph.on;
            std::printf("Decrypt worst screen: %zu/%zu boxes, %zu/%zu beams, %zu/%zu back glyphs.\n", boxes, arcade::kBoxes, beams,
                        arcade::kBeams, back, arcade::kBackGlyphs);
            assert(bodies == decrypt::kPackets && boxes < arcade::kBoxes && beams < arcade::kBeams && back < arcade::kBackGlyphs);
            assert(frame.front[0].text == "DECRYPTING: 26%" && frame.front[1].text == decrypt::kCore && frame.front[2].text == "[P] PAUSE");
        }
    }

    std::puts("Progression, palette, glyph indices, rejected-word, token, slot machine, anomaly, exploit, Wild Wasteland, bonus XP, reveal, terminal kind, log wrap, breathing, direct launch, arcade intros, pause, cursor, sticks, arcade input, sound, shake, Pong, Decrypt, Sector Zero, Lucky 21, Feral Horde, HELIOS CIRCUIT and V.A.T.S. BANKSHOT tests passed.");
}
