#pragma once

#include "ArcadeFeedback.h"
#include <algorithm>
#include <array>
#include <string_view>

namespace lucky21 {

using arcade::sfx::Cue;
namespace sound {
constexpr Cue shuffle{arcade::sfx::Phase,   0x14AEF1, .64f, 0, 5};
constexpr Cue deal   {arcade::sfx::Contact, 0x14AEEE, .78f, 0, 4};
constexpr Cue flip   {arcade::sfx::Contact, 0x14AEF4, .70f, 0, 4};
constexpr Cue chips  {arcade::sfx::Reward,  0x14AEF2, .66f, 0, 6};
constexpr Cue collect{arcade::sfx::Phase,   0x14AEEF, .42f, 0, 5};
constexpr Cue house  {arcade::sfx::Damage,  0x14B277, .49f, 0, 5};
constexpr Cue lost   {arcade::sfx::Finish,  0x154022, .58f, 0, 9};
constexpr Cue burn   {arcade::sfx::Hazard,  0x018E9D, .34f, 0, 5};
}

enum class Phase { Shuffle, Deal, Player, Scan, Burn, Hit, Dealer, Result, End };
enum class Action { Hit, Scan, Stand, None };
enum class Line { Welcome, Scan, Burn, Bust, Win, Lose, TwentyOne, Push, None };

inline const char* Quip(int level, Line line)
{
    static constexpr const char* lines[][8] = {
        {"GOOD LUCK!", "SCREEN FLICKERED?", "WHERE'D IT GO?", "OOPS. TOO MANY!",
         "NICE HAND!", "I WON?", "WOW! TWENTY-ONE!", "TWICE THE FUN!"},
        {"PLACE YOUR BETS.", "EYES ON YOUR CARDS.", "CLEAN CUT.", "GREEDY.",
         "WELL PLAYED.", "HOUSE WINS.", "LUCKY DRAW.", "DOUBLE STAKES."},
        {"HOUSE ALWAYS WINS.", "QUIT POKING MY RNG.", "THAT WAS MINE!", "HA! BUSTED.",
         "MY CHIPS!", "PAY UP.", "CHECK YOUR SLEEVES.", "FEELING LUCKY?"}
    };
    return line == Line::None ? "" : lines[level < 2 ? 0 : level == 2 ? 1 : 2][static_cast<int>(line)];
}

// Cards are 0..51, four suits of A..K. Even the cheapest twelve cards total 24.
struct Hand {
    std::array<int, 12> cards{};
    int count = 0;
    int low = 0;
    bool ace = false;
    void Add(int card) {
        cards[count++] = card;
        low += (std::min)(card % 13 + 1, 10);
        ace |= card % 13 == 0;
    }
    bool Soft() const { return ace && low <= 11; }
    int Total() const { return low + (Soft() ? 10 : 0); }
};

struct Game {
    int level = 0, luck = 0, charges = 0, selected = 1;
    int you = 0, cpu = 0, stake = 1, round = 0, winner = 0;
    int outcome = 0; // +1 player, -1 house, 0 push
    bool peek = false, luckyUsed = false, freeScan = false, bonus = false;
    Hand player, dealer;
    std::array<int, 52> deck{};
    int left = 0;
    Phase phase = Phase::Shuffle;
    Line spoken = Line::None;
    unsigned spokenAt = 0;
    Line Say(Line line) {
        spokenAt = now;
        spoken = line;
        return line;
    }
    unsigned now = 0, since = 0;
    arcade::Feedback feedback;
    unsigned Age() const { return now - since; }
    int Top() const { return left ? deck[left - 1] : -1; }
    void Enter(Phase next) { phase = next; since = now; }
    bool MustHit() const {
        return dealer.Total() < 17 || (level >= 2 && dealer.Total() == 17 && dealer.Soft());
    }
};

template<class Random>
void Shuffle(Game& g, Random& random)
{
    // If a very long hand exhausts the shoe, recycle discards only.
    std::array<bool, 52> held{};
    for (auto h : {&g.player, &g.dealer})
        for (int i = 0; i < h->count; ++i) held[h->cards[i]] = true;
    g.left = 0;
    for (int c = 0; c < 52; ++c) if (!held[c]) g.deck[g.left++] = c;
    for (int n = g.left; n > 1; --n) std::swap(g.deck[n - 1], g.deck[random(n)]);
    g.feedback.Sound(sound::shuffle);
}

template<class Random>
void BeginHand(Game& g, Random& random)
{
    ++g.round;
    g.Say(g.round == 1 ? Line::Welcome : Line::None);
    g.player = g.dealer = {};
    g.peek = g.freeScan = g.bonus = false;
    if (g.left < 10) Shuffle(g, random);
    g.Enter(Phase::Shuffle);
}

template<class Random>
Game Start(unsigned now, int level, int luck, Random&& random)
{
    Game g;
    g.now = now;
    g.level = std::clamp(level, 0, 4);
    g.luck = std::clamp(luck, 0, 10);
    g.charges = 6 - g.level;
    BeginHand(g, random);
    return g;
}

inline Line Settle(Game& g)
{
    g.Enter(Phase::Result);
    g.peek = false;
    const int a = g.player.Total(), b = g.dealer.Total();
    g.outcome = a > 21 ? -1 : b > 21 || a > b ? 1 : a < b ? -1 : 0;
    if (!g.outcome) {
        g.stake = 2;
        g.feedback.Sound(sound::collect);
        return g.Say(Line::Push);
    }
    int& score = g.outcome > 0 ? g.you : g.cpu;
    score = (std::min)(3, score + g.stake);
    g.feedback.Sound(g.outcome > 0 ? sound::chips : score == 3 ? sound::lost : sound::house);
    if (a > 21 || b > 21) g.feedback.shake.Kick(g.now, 3, 2, 180);
    return g.Say(a > 21 ? Line::Bust : g.outcome < 0 ? Line::Lose : a == 21 ? Line::TwentyOne : Line::Win);
}

// One transition at a time. The top card stays in the shoe until someone takes or burns it.
template<class Random>
Line Step(Game& g, unsigned now, Action action, Random&& random)
{
    g.feedback.BeginFrame();
    g.now = now;
    const auto age = g.Age();
    const auto take = [&](Hand* hand) {
        const int card = g.deck[--g.left];
        if (hand) {
            hand->Add(card);
            g.feedback.Sound(sound::deal);
        }
        g.peek = g.freeScan = false;
        if (!g.left) Shuffle(g, random);
    };
    switch (g.phase) {
    case Phase::Shuffle:
        if (age >= 260) {
            take(&g.player);
            g.Enter(Phase::Deal);
        }
        break;
    case Phase::Deal:
        if (age < 190) break;
        if (g.dealer.count < 2) {
            take(g.player.count == g.dealer.count ? &g.player : &g.dealer);
            g.Enter(Phase::Deal);
        } else if (g.player.Total() == 21 || g.dealer.Total() == 21) {
            // A two-card 21 ends the hand immediately. Two naturals push.
            return Settle(g);
        } else g.Enter(Phase::Player);
        break;
    case Phase::Player:
        if (action == Action::Stand) {
            g.Enter(Phase::Dealer);
            g.feedback.Sound(arcade::sfx::opponent);
        } else if (action == Action::Hit) {
            take(&g.player);
            g.Enter(Phase::Hit);
            if (g.player.Total() == 21) {
                ++g.charges;
                g.bonus = true;
                g.feedback.Sound(arcade::sfx::boost);
            }
        } else if (action == Action::Scan) {
            if (g.charges <= 0) {
                g.feedback.Sound(arcade::sfx::blocked);
                g.selected = 0;
                break;
            }
            if (g.peek) {
                --g.charges;
                take(nullptr);
                g.Enter(Phase::Burn);
                g.feedback.Sound(sound::burn);
                g.feedback.shake.Kick(now, 2, 0, 135);
                return g.Say(Line::Burn);
            }
            g.peek = true;
            g.freeScan = !g.luckyUsed && static_cast<int>(random(100)) < 2 * g.luck;
            if (g.freeScan) g.luckyUsed = true;
            else --g.charges;
            g.Enter(Phase::Scan);
            g.feedback.Sound(sound::flip);
            g.feedback.Sound(g.freeScan ? arcade::sfx::boost : arcade::sfx::scan);
            return g.Say(Line::Scan);
        }
        if (g.charges <= 0 && g.selected == 1) g.selected = 0;
        break;
    case Phase::Scan:
    case Phase::Burn:
        if (age >= 320) g.Enter(Phase::Player);
        break;
    case Phase::Hit:
        if (age < (g.bonus ? 880u : 265u)) break;
        if (g.player.Total() > 21) return Settle(g);
        g.Enter(g.bonus ? Phase::Dealer : Phase::Player);
        break;
    case Phase::Dealer:
        if (age < 475) break;
        if (!g.MustHit()) return Settle(g);
        take(&g.dealer);
        g.Enter(Phase::Dealer);
        break;
    case Phase::Result:
        if (age < 1430) break;
        if (g.you == 3 || g.cpu == 3) {
            g.winner = g.you == 3 ? 1 : 2;
            g.Enter(Phase::End);
        } else {
            if (g.outcome) g.stake = 1;
            BeginHand(g, random);
        }
        break;
    case Phase::End: break;
    }
    return Line::None;
}

inline bool Finished(const Game& g)
{
    return g.phase == Phase::End && g.Age() >= (g.winner == 1 ? 3050u : 1100u);
}

} // namespace lucky21
