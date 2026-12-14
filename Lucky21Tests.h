#pragma once
#include "Lucky21View.h"
#include <cassert>
#include <random>

inline void TestLucky21()
{
    using namespace lucky21;
    auto high = [](int n) { return n-1; };
    auto low = [](int) { return 0; };
    const auto advance = [&](Game& g, Action a = Action::None) {
        return Step(g,g.now+2000,a,high);
    };
    auto table = [&]() {
        Game g = Start(0,2,5,high);
        // Eight + eight vs ten + six. King on top, five beneath it.
        int slot = 0;
        for (int card : {7,9,20,5,12,4}) {
            const auto pos = std::find(g.deck.begin(),g.deck.end(),card);
            std::iter_swap(pos,g.deck.end()-1-slot++);
        }
        for (int i=0; i<5; ++i) advance(g);
        assert(g.phase==Phase::Player && g.left==48 && g.Top()==12);
        assert(g.player.Total()==16 && g.dealer.Total()==16);
        return g;
    };
    {
        auto g=table();
        assert(advance(g,Action::Scan)==Line::Scan);
        assert(g.charges==3 && g.peek && g.left==48);
        Step(g,g.now+50,Action::Scan,high);
        assert(g.phase==Phase::Scan && g.charges==3);
        advance(g);
        auto hit=g;
        advance(hit,Action::Hit);
        assert(advance(hit)==Line::Bust && hit.cpu==1 && hit.player.Total()==26);
        advance(g,Action::Stand);
        advance(g);
        assert(g.dealer.Total()==26 && !g.peek && g.left==47);
        assert(advance(g)==Line::Win && g.you==1);
        advance(g);
        assert(g.left==47 && g.Top()==4 && g.round==2 && g.charges==3);
    }
    {
        auto g=table();
        Step(g,g.now+1,Action::Scan,low);
        assert(g.freeScan && g.luckyUsed && g.charges==4);
        advance(g);
        assert(advance(g,Action::Scan)==Line::Burn && g.charges==3 && g.Top()==4);
        advance(g);
        Step(g,g.now+1,Action::Scan,low);
        assert(g.peek && !g.freeScan && g.charges==2);
        advance(g);
        advance(g,Action::Hit);
        assert(g.bonus && g.charges==3 && g.player.Total()==21);
        advance(g);
        assert(g.phase==Phase::Dealer && g.charges==3);
    }
    {
        auto g=table();
        g.charges=1;
        advance(g,Action::Scan);
        advance(g);
        advance(g,Action::Scan);
        assert(!g.charges && g.peek && g.Top()==12);
        assert(Settle(g)==Line::Push && g.stake==2 && !g.peek);
        assert(Settle(g)==Line::Push && g.stake==2);
        g.you=2;
        g.dealer.Add(12);
        Settle(g);
        assert(g.you==3 && !g.winner);
        advance(g);
        assert(g.winner==1 && !Finished(g));
        advance(g);
        advance(g);
        assert(Finished(g));
    }
    {
        Game g;
        g.dealer.Add(0); g.dealer.Add(5);
        assert(g.dealer.Soft() && !g.MustHit());
        g.level=2;
        assert(g.MustHit());
        g.dealer.Add(13); g.dealer.Add(8);
        assert(g.dealer.Total()==17 && !g.dealer.Soft() && !g.MustHit());
        g.player.Add(12); g.player.Add(26);
        g.cpu=2;
        assert(Settle(g)==Line::TwentyOne && !g.charges);
        g.player.Add(11);
        assert(g.player.Total()==21);
        g.player.Add(2);
        Settle(g); advance(g); advance(g);
        assert(g.winner==2 && Finished(g));
    }
    {
        auto g=table();
        g.left=1;
        g.deck[0]=4;
        advance(g,Action::Hit);
        assert(g.left==47 && g.player.Total()==21);
        for (int i=0; i<g.left; ++i)
            for (int held : {4,7,20,5,9}) assert(g.deck[i]!=held);
        g.left=9;
        BeginHand(g,high);
        assert(g.left==52 && g.player.count==0 && g.dealer.count==0);
    }
    {
        Game g=table();
        g.feedback.BeginFrame();
        advance(g,Action::Scan);
        int heard=0;
        g.feedback.Flush(g.now,.5f,[&](unsigned form,float gain,int) {
            assert((form==sound::flip.form || form==arcade::sfx::scan.form) && gain>0 && gain<=.5f);
            ++heard;
        });
        assert(heard==2);
        advance(g);
        advance(g,Action::Scan);
        g.feedback.Flush(g.now,0,[&](unsigned,float,int) { ++heard; });
        assert(heard==2);
    }
    {
        Game g;
        g.Enter(Phase::Result);
        for (int c : {13,16,19,21}) g.player.Add(c);
        for (int c : {14,15,17,18}) g.dealer.Add(c);
        assert(g.player.Total()==21);
        const auto f=View(g,665,476,"W","L");
        assert(!f.boxes.back().on && !f.beams.back().on && !f.back.back().on);
        g.player={};
        for (int c : {0,13,26,39,1,14,27,40,2,15,28}) g.player.Add(c);
        const auto longHand=View(g,665,476,"W","L");
        assert(!longHand.boxes.back().on && !longHand.beams.back().on && !longHand.back.back().on);
    }
    {
        // Deliberately stress both rows beyond what a single live shoe permits.
        // Every rank, suit and control must survive the shared tile limits.
        Game g;
        g.level=4;
        g.left=1;
        g.deck[0]=22;
        g.peek=true;
        g.freeScan=true;
        g.Say(Line::Scan);
        for (int n=1; n<=12; ++n) {
            g.player.Add(22);
            g.dealer.Add(22);
            for (int i=0; i<n; ++i) {
                const auto card=CardSlot(n,i,playerY);
                const auto last=DealSlot(n,i,playerY,1.f/(160.f*160.f));
                assert(std::round(last.x)==card.x && std::round(last.y)==card.y &&
                       std::round(last.w)==card.w && std::round(last.h)==card.h);
                assert(card.x-card.w/2>133 && card.x+card.w/2<totalX-43);
                assert(card.y-card.h/2>=324 && card.y+card.h/2<=522);
                for (int j=0; j<i; ++j) {
                    const auto prev=CardSlot(n,j,playerY);
                    assert(std::abs(prev.y-card.y)>card.h || std::abs(prev.x-card.x)>card.w);
                }
            }
            for (int frame=0;frame<=20;++frame) {
                const float moving=frame/20.f;
                for (int i=0;i<n;++i) for (int j=0;j<i;++j) {
                    const auto a=DealSlot(n,i,playerY,moving), b=DealSlot(n,j,playerY,moving);
                    assert(2*std::abs(a.x-b.x)>a.w+b.w || 2*std::abs(a.y-b.y)>a.h+b.h);
                }
            }
            for (auto phase : {Phase::Player,Phase::Scan,Phase::Hit}) {
                g.Enter(phase);
                g.now+=190;
                const auto f=View(g,920,630,"W","L",true);
                assert(!f.boxes.back().on && !f.beams.back().on && !f.back.back().on && !f.front.back().on);
                int ranks=0, buttons=0;
                for (const auto& glyph:f.back) if (glyph.on && glyph.text=="10") ++ranks;
                for (const auto& glyph:f.front) if (glyph.on && glyph.y==579) ++buttons;
                assert(ranks==4*n+2 && buttons==3);
            }
        }
    }
    {
        // Last millisecond of a slide, first settled frame, then a dealer
        // draw. Every player frame and pip must keep its tile and rectangle.
        Game g;
        for (int c : {0,13,26,39,1,14,27}) g.player.Add(c);
        g.dealer.Add(5); g.dealer.Add(6);
        g.Enter(Phase::Hit);
        g.now = 159;
        const auto landing = View(g,920,630,"W","L",true);
        const auto stable = [&](const auto& f) {
            int count = 0;
            for (std::size_t i=0; i<f.boxes.size(); ++i) {
                const auto& a = landing.boxes[i];
                if (!a.on || a.x < 140 || a.x > 660 || std::abs(a.y-playerY)>60) continue;
                const auto& b = f.boxes[i];
                assert(b.on && b.width==a.width && b.height==a.height && b.x==a.x && b.y==a.y);
                assert(b.depth==a.depth && b.alpha==a.alpha && (b.alpha==1 ? b.depth==3 : b.depth<2));
                ++count;
            }
            assert(count > 35);
            count = 0;
            for (std::size_t i=0; i<f.beams.size(); ++i) {
                const auto& a = landing.beams[i];
                if (!a.on || a.x < 140 || a.x > 660 || std::abs(a.y-playerY)>60) continue;
                const auto& b = f.beams[i];
                assert(b.on && b.length==a.length && b.thick==a.thick && b.x==a.x && b.y==a.y);
                assert(b.depth==a.depth && b.alpha==1);
                ++count;
            }
            assert(count==7*6);
        };
        ++g.now;
        stable(View(g,920,630,"W","L",true));
        g.dealer.Add(2);
        g.Enter(Phase::Dealer);
        stable(View(g,920,630,"W","L",true));
        g.now += 170;
        stable(View(g,920,630,"W","L",true));
    }
    for (int level : {0,2,4}) for (int i=0; i<int(Line::None); ++i) {
        auto g = table();
        g.level = level;
        g.Say(static_cast<Line>(i));
        g.freeScan = g.spoken == Line::Scan;
        for (unsigned elapsed : {0u,1950u,2100u}) {
            g.now = g.spokenAt + elapsed;
            const auto f = View(g,920,630,"W","L",true);
            std::string reply;
            bool bonus = false, status = false;
            for (const auto& s : f.front) if (s.on) {
                if (s.x==398) { assert(s.y==288); status=true; }
                if (s.x!=72) continue;
                assert(s.y>=254 && s.y<=310 && s.fit.width>0 && s.fit.width<=126 && s.fit.height<=24);
                if (s.text=="LUCKY BREAK!") bonus=true;
                else {
                    if (!reply.empty()) reply += " ";
                    reply += s.text;
                }
            }
            assert(status && reply==(elapsed<2100 ? Quip(level,g.spoken) : ""));
            assert(bonus==(elapsed<2100 && g.freeScan));
            int rails=0;
            for (const auto& b : f.beams) if (b.on && b.alpha==.6f) {
                assert(b.y==288 && b.x-b.length/2>135);
                ++rails;
            }
            assert(rails==2);
        }
    }
    std::mt19937 gen(1327);
    auto random = [&](int n) { return gen()%n; };
    for (int level=0; level<5; ++level) {
        for (int match=0; match<100; ++match) {
            auto g=Start(~0u-700,level,match%11,random);
            assert(g.charges==6-level);
            for (int tick=0; !Finished(g); ++tick) {
                assert(tick<800 && g.charges>=0 && g.left>0);
                std::array<bool,52> seen{};
                auto check = [&](int c) { assert(c>=0 && c<52 && !seen[c]); seen[c]=true; };
                for (int i=0;i<g.left;++i) check(g.deck[i]);
                for (const auto h : {&g.dealer,&g.player})
                    for (int i=0;i<h->count;++i) check(h->cards[i]);
                if (match<10) {
                    const auto f=View(g,665,476,"HOUSE BROKEN","HOUSE WINS");
                    assert(!f.boxes.back().on && !f.beams.back().on && !f.back.back().on);
                    for (const auto& b:f.boxes) if(b.on) assert(b.x>=0 && b.x<=665 && b.y>=0 && b.y<=476);
                    const auto full=View(g,920,630,"HOUSE BROKEN","HOUSE WINS",true);
                    assert(!full.boxes.back().on && !full.beams.back().on && !full.back.back().on && !full.front.back().on);
                    for (const auto& b:full.boxes) if (b.on)
                        assert(b.x>=0 && b.x<=920 && b.y>=0 && b.y<=630);
                }
                const auto a = g.phase==Phase::Player ? static_cast<Action>(random(3)) : Action::None;
                Step(g,g.now+2000,a,random);
            }
            assert((g.you==3)!=(g.cpu==3));
        }
    }
}
