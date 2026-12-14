#pragma once

#include "Lucky21.h"
#include "Arcade.h"
#include "ArcadeLayout.h"

namespace lucky21 {

constexpr unsigned kGold = 0xFFC961, kRed = 0xFF8276;

// Keep six complete cards across the first row when a ninth opens the second.
// The two rows fit between the header, the fixed status line and the controls.
constexpr arcade::Point shoe{841, 288};
constexpr float dealerY = 155, playerY = 423, totalX = 709;
struct Slot { float x, y, w, h; };
inline Slot CardSlot(int n, int index, float y) {
    const bool split = n > 8;
    const bool lower = split && index >= 6;
    const int count = split ? (lower ? n - 6 : 6) : n;
    const float w = split ? 72.f : n <= 4 ? 100.f : n == 5 ? 94.f : n == 6 ? 78.f : n == 7 ? 67.f : 58.f;
    const float h = split ? 96.f : (std::max)(106.f, w * 1.36f);
    const float gap = split || n >= 7 ? 7.f : n >= 5 ? 9.f : 14.f;
    const float column = (lower ? index - 6 : index) - (count - 1) * .5f;
    // Interpolate toward whole pixels. A half-pixel target rounds differently
    // on the last frame when approached from the left instead of the right.
    return {std::round(398 + column * (w + gap)), y + (split ? (lower ? 51.f : -51.f) : 0), w, std::round(h)};
}

// moving runs from 1 (just dealt) to 0 (settled). On the first split,
// separate the rows vertically before spreading them across each other.
inline Slot DealSlot(int n, int i, float y, float moving) {
    const auto to = CardSlot(n,i,y);
    if (moving <= 0) return to;
    const auto from = i == n-1 ? Slot{shoe.x,shoe.y,100,136} : CardSlot(n-1,i,y);
    const auto mix = [](Slot a, Slot b, float t) {
        return Slot{a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, a.w+(b.w-a.w)*t, a.h+(b.h-a.h)*t};
    };
    // Later deals must also clear the first row before travelling left.
    if (n < 9 || (n > 9 && i < n-1)) return mix(to,from,moving);
    const Slot split{from.x,to.y,from.w,to.h};
    return moving > .5f ? mix(split,from,2*moving-1) : mix(to,split,2*moving);
}

// The terminal font has no dependable suit glyphs, so draw the four pips with solid tiles.
struct Table {
    arcade::Painter paint;
    arcade::Layout layout;
    bool full;
    void Caption(float x, float y, const std::string& text, unsigned rgb = 0, float a = 1, int font = 5,
                 float maxW = 0, float maxH = 0) {
        const auto p = layout.Screen({x, y});
        paint.AddFront({true, p.x, p.y, a, 0, text, rgb, font, {maxW*layout.sx,maxH*layout.sy}});
    }
    void Box(float x, float y, float w, float h, float alpha = 1, unsigned rgb = 0, float angle = 0) {
        paint.AddBox({true, layout.x+x*layout.sx, layout.y+y*layout.sy, w*layout.sx, h*layout.sy, alpha, 0, rgb, angle});
    }
    void Edge(float x, float y, float w, float h, float alpha, unsigned rgb) {
        paint.AddBeam({true, layout.x+x*layout.sx, layout.y+y*layout.sy, w*layout.sx, h*layout.sy, 0, alpha, 0, rgb});
    }
    void Frame(float x, float y, float w, float h, float a = 1, unsigned rgb = 0) {
        for (float s : {-1.f, 1.f}) {
            Edge(x, y+s*h/2, w+2, 2, a, rgb);
            Edge(x+s*w/2, y, 2, h, a, rgb);
        }
    }
    void Text(float x, float y, const std::string& text, unsigned rgb = 0, float a = 1) {
        paint.AddBack({true, layout.x+x*layout.sx, layout.y+y*layout.sy, a, 0, text, rgb});
    }
    // Keep the deck and controls in front, leaving two back glyphs per rank.
    void Legend(float x, float y, const std::string& text, unsigned rgb = 0, float a = 1) {
        if (full) Caption(x,y,text,rgb,a);
        else Text(x,y,text,rgb,a);
    }
    void Big(float x, float y, const std::string& text) {
        paint.AddLabel({true, layout.x+x*layout.sx, layout.y+y*layout.sy, 1, text});
    }
    // Snap shared boundaries, not each strip's width independently. The
    // translucent stock, border and pip must never compete at equal depth.
    void CardRect(float x, float y, float w, float h, bool beam, float depth, float alpha, unsigned rgb) {
        const auto p = layout.Screen({x,y});
        const float l = std::round(p.x-w*layout.sx/2), r = std::round(p.x+w*layout.sx/2);
        const float t = std::round(p.y-h*layout.sy/2), b = std::round(p.y+h*layout.sy/2);
        if (beam) paint.AddBeam({true,(l+r)/2,(t+b)/2,r-l,b-t,0,alpha,0,rgb,depth});
        else paint.AddBox({true,(l+r)/2,(t+b)/2,r-l,b-t,alpha,0,rgb,0,depth});
    }
    void Suit(float x, float y, int suit, unsigned color, float scale) {
        // Use the beam pool for a couple of strips per pip. This leaves room
        // for both long hands, the face, a revealed card and bonus sparks.
        int strips = 0;
        const auto strip = [&](float dx, float dy, float w, float h) {
            if (full) CardRect(x+dx*scale,y+dy*scale,w*scale,h*scale,strips++ < 2,3.f,1,color);
            else Box(x+dx*scale,y+dy*scale,w*scale,h*scale,1,color);
        };
        // Widths in 4-pixel cells. Negative rows are split by a centre notch.
        static constexpr int shape[4][9] = {
            { 1, 3, 5, 7, 9, 9,-7, 1, 3}, // spades
            {-5,-7, 9, 9, 7, 5, 3, 1, 0}, // hearts
            { 2, 4, 4, 2, 8, 9,-7, 1, 3}, // clubs
            { 1, 3, 5, 7, 9, 7, 5, 3, 1}
        };
        for (int i=0; i<9; ++i) {
            const int cells = shape[suit][i];
            const float cy = (i-4)*4.f;
            if (cells>0) {
                int rows = 1;
                while (i+rows<9 && shape[suit][i+rows]==cells) ++rows;
                strip(0,cy+2.f*(rows-1),4.f*cells,4.f*rows);
                i += rows-1;
            }
            if (cells<0) {
                const float half = (-cells-1)*2.f;
                for (float s : {-1.f,1.f}) strip(s*(half/2+2),cy,half,4);
            }
        }
    }
    void Card(float x, float y, int card, unsigned rgb = 0, float w = 78, float h = 106) {
        static constexpr const char* ranks[] = {"A","2","3","4","5","6","7","8","9","10","J","Q","K"};
        if (full) {
            x = std::round(x);
            y = std::round(y);
            w = std::round(w);
            h = std::round(h);
            CardRect(x,y,w-2,h-2,false,1.5f,.075f,rgb);
            for (float s : {-1.f,1.f}) {
                CardRect(x,y+s*h/2,w+2,2,true,2.f,1,rgb);
                CardRect(x+s*w/2,y,2,h-2,true,2.f,1,rgb);
            }
        } else {
            Frame(x,y,w,h,1,rgb);
            Box(x,y,w-2,h-2,.075f,rgb);
        }
        const auto rank = ranks[card%13];
        const float shift = full ? (std::min)(w/2 - 22.f, (std::max)(0.f,w-58.f)) : w >= 70 ? 17.f : 0.f;
        Text(x-shift,y-h/2+19,rank,rgb);
        Text(x+shift,y+h/2-19,rank,rgb);
        Suit(x,y,card/13,rgb,h/106.f);
    }
    void Spread(const Hand& hand, float y, float moving) {
        const int n = hand.count;
        for (int i=0; i<n; ++i) {
            const auto card = DealSlot(n,i,y,moving);
            Card(card.x,card.y,hand.cards[i],0,card.w,card.h);
        }
    }
    void Compact(const Hand& hand, float y, float moving) {
        const int n = hand.count;
        const float w = n >= 4 ? 56.f : 78.f;
        for (int i=0; i<n; ++i) {
            const float t = i+1 == n ? moving : 0;
            if (n > 4 && i < n-1) {
                // Compact older cards into two rows; keep the newest card full size.
                const float x = 161.f + (i%5)*37.f;
                const float cy = y + (i/5 ? 27.f : -27.f);
                Frame(x,cy,35,49,.55f);
                const int r = hand.cards[i]%13;
                Text(x,cy,r == 9 ? "10" : std::string(1,"A23456789TJQK"[r]));
                continue;
            }
            const float x = n>4 ? 366.f : 269.f + (i-(n-1)*.5f)*(w+9);
            Card(x+(585-x)*t,y+(211-y)*t,hand.cards[i],0,w);
        }
    }
    void Total(const Hand& hand, float y, float moving) {
        if (!hand.count || moving > .15f) return;
        const int value = hand.Total();
        const float x = full ? totalX : 453.f;
        Big(x,y,std::to_string(value));
        if (value > 21) Text(x,y+37,"BUST",kRed);
        else if (value == 21) Text(x,y+(full ? 51.f : 37.f),"***",kGold);
        else if (hand.Soft()) Text(x,y+37,"SOFT",0,.73f);
    }
    void Row(const Hand& hand, float y, float moving) {
        if (!full) {
            Compact(hand,y,moving);
            Total(hand,y,moving);
            return;
        }
        // Reserve a fixed slice even for an empty hand. Dealing to the
        // other row or changing SOFT/BUST must never reassign settled tiles.
        const auto start = paint;
        Spread(hand,y,moving);
        Total(hand,y,moving);
        const auto n = hand.cards.size();
        paint.boxes = start.boxes + n*8; // fill and up to seven strips
        paint.beams = start.beams + n*6; // frame and two strips
        paint.back = start.back + n*2 + 1;
        paint.labels = start.labels + 1;
    }
    void Reply(const Game& g, const std::string& luckyBreak) {
        const unsigned age = g.now - g.spokenAt;
        if (g.spoken == Line::None || age >= 2100) return;
        const float a = .85f * arcade::Fade(age > 1800 ? age - 1800 : 0,300);
        const std::string line = Quip(g.level,g.spoken);
        // Split at the space nearest the middle. Leave the last line for
        // the configurable free-scan message, clear of the player's icon.
        std::size_t split = std::string::npos;
        if (line.size() > 10) {
            const auto mid = line.size()/2;
            const auto left = line.rfind(' ',mid), right = line.find(' ',mid);
            split = left == std::string::npos || (right != std::string::npos && right-mid < mid-left) ? right : left;
        }
        Caption(72,254,line.substr(0,split),0,a,3,126,24);
        if (split != std::string::npos) Caption(72,280,line.substr(split+1),0,a,3,126,24);
        if (g.freeScan && g.spoken == Line::Scan && !luckyBreak.empty())
            Caption(72,310,luckyBreak,kGold,a,3,126,23);
    }
    void Face(const Game& g) {
        const bool result = g.phase == Phase::Result;
        const bool mad = result && g.outcome > 0;
        const bool shock = g.player.Total() == 21;
        const bool wink = g.peek && g.freeScan;
        const unsigned ink = shock ? kGold : mad ? kRed : 0;
        const unsigned tick = g.now%3100;
        const float y = (full ? 120.f : 90.f) + 1.8f*std::sin(float(g.now%3200)*.001963495f);
        Frame(72,y,88,57,1,ink);
        Frame(72,y,78,47,.47f,ink);
        Box(72,y,76,45,.085f,ink);
        for (float s : {-1.f,1.f}) {
            Box(72+s*49,y,6,22,.8f,ink);
            const bool shut = tick < 110 || (wink && s < 0) || (g.peek && !wink);
            Box(72+s*16+(g.peek?4:0),y-7,shut?14.f:8.f,shut?3.f:13.f,1,ink);
            if (mad || g.level>=3)
                Box(72+s*16,y-16,20,3,1,ink,-s*(mad?.43f:.23f));
            if (!shock) {
                const float slope = mad ? .4f : g.peek ? 0.f : -.35f;
                Box(72+s*9,y+11,20,3,1,ink,s*slope);
            }
            Box(72+s*10,y+39,12,12,1,ink,.7854f);
        }
        if (shock) Frame(72,y+11,12,11,1,ink);
        Box(72,y+39,7,7,1,ink);
    }
    void Points(float y, int value) {
        for (int i=0; i<3; ++i) {
            const bool lit = i<value;
            Box(45.f+i*27,y,20,9,lit?1.f:.22f,lit?kGold:0);
        }
    }
};

inline arcade::Frame View(const Game& g, float width, float height,
                          const std::string& win, const std::string& lose,
                          bool full = false, const std::string& pause = "[P] PAUSE",
                          const std::string& luckyBreak = "LUCKY BREAK!")
{
    arcade::Frame f;
    Table t{{f}, full ? arcade::Terminal(width,height) : arcade::Layout{width/665.f,height/476.f}, full};
    const auto age = g.Age();
    if (g.phase == Phase::End) {
        if (g.winner == 1) arcade::DrawConnectTransition(t.paint,width,height,age,win,kGold);
        else {
            t.Big(full ? 460.f : 332.f,full ? 280.f : 210.f,lose);
            t.Text(full ? 460.f : 332.f,full ? 350.f : 265.f,"BACK TO TERMINAL",kRed);
        }
        return f;
    }
    const bool deal = g.phase == Phase::Deal;
    const bool player = g.phase == Phase::Player;
    const bool result = g.phase == Phase::Result;
    const bool hit = g.phase == Phase::Hit || (deal && g.player.count>g.dealer.count);
    const bool draw = (deal && !hit) || (g.phase == Phase::Dealer && g.dealer.count>2);
    const float slide = arcade::Fade(age,160);
    constexpr const char* levels[] = {"V.EASY","EASY","AVG","HARD","V.HARD"};
    const auto rule = g.level>=2?"HIT SOFT 17":"STAND 17";
    const auto luck = "LCK "+std::to_string(g.luck);
    const auto round = "HAND "+std::to_string(g.round);
    if (full) {
        t.Caption(83,23,"LUCKY 21");
        t.Caption(225,23,round);
        t.Caption(391,23,rule,0,.8f);
        t.Caption(545,23,levels[g.level],0,.8f);
        t.Caption(653,23,luck,g.freeScan?kGold:0);
        t.Caption(arcade::pauseHint.x,arcade::pauseHint.y,pause,0,.84f,3);
        t.Edge(460,44,888,2,.62f,0);
    } else {
        t.Text(76,19,round);
        t.Text(235,19,rule,0,.8f);
        t.Text(402,19,levels[g.level],0,.8f);
        t.Text(574,19,luck,g.freeScan?kGold:0);
        t.Edge(332,39,642,2,.62f,0);
    }
    t.Big(72,full?388.f:277.f,">_");
    t.Row(g.dealer,full?dealerY:116.f,draw?slide*slide:0);
    t.Row(g.player,full?playerY:307.f,hit?slide*slide:0);
    t.Face(g);
    t.Text(72,full?190.f:155.f,"DEALER");
    t.Points(full?220.f:179.f,g.cpu);
    t.Text(72,full?450.f:333.f,"YOU");
    t.Points(full?480.f:357.f,g.you);

    const bool scan = g.phase == Phase::Scan;
    const bool burn = g.phase == Phase::Burn;
    const unsigned deckColor = burn ? kRed : g.peek ? kGold : 0;
    const auto deck = full ? shoe : arcade::Point{585,211};
    const float w = full ? 100.f : 78.f, h = full ? 136.f : 106.f;
    t.Text(deck.x,deck.y-h/2-47,burn?"BURN":g.peek?"SCAN":"NEXT",deckColor);
    for (int i=1; i<=2; ++i) {
        t.Edge(deck.x+i*5,deck.y-h/2-i*5,w+2,2,.52f,deckColor);
        t.Edge(deck.x+w/2+i*5,deck.y-i*5,2,h,.52f,deckColor);
    }
    bool covered = false;
    if (full && (draw || hit) && slide > 0) {
        const int n = hit ? g.player.count : g.dealer.count;
        if (n > 0) {
            const auto last = DealSlot(n,n-1,hit ? playerY : dealerY,slide*slide);
            covered = 2*std::abs(last.x-deck.x) < w+last.w && 2*std::abs(last.y-deck.y) < h+last.h;
        }
    }
    if (g.peek && (!scan || age>=180)) t.Card(deck.x,deck.y,g.Top(),kGold,w,h);
    else if (!covered) {
        t.Frame(deck.x,deck.y,w,h,1,deckColor);
        for (int i=-4; i<=4; ++i) {
            const float dx = burn ? 10.f*std::sin(float(age)*.08f+i) : 0;
            t.Edge(deck.x+dx,deck.y+i*(full?14.f:11.f),w-9,4,.23f,deckColor);
        }
        t.Text(deck.x,deck.y,burn?"###":scan?"%?!":"[?]",deckColor);
    }
    t.Legend(deck.x,deck.y+h/2+32,std::to_string(g.left)+" LEFT",0,.8f);
    t.Legend(deck.x,deck.y+h/2+86,g.stake==2?"POT X2":"POT X1",g.stake==2?kGold:0);
    if (full) t.Edge(764,288,2,462,.25f,0);
    else t.Edge(519,210,2,305,.25f,0);

    std::string message;
    unsigned color = 0;
    if (result) {
        message = !g.outcome ? "PUSH / NEXT X2" :
            std::string(g.outcome>0?"YOU +":"DEALER +")+std::to_string(g.stake);
        color = g.outcome<0?kRed:kGold;
    } else if (burn) { message = "CARD BURNED"; color = kRed; }
    else if (g.phase == Phase::Dealer) message = "DEALER TURN";
    else if (scan) { message = "DECODING..."; color = kGold; }
    else if (g.freeScan) { message = "LUCKY! FREE SCAN"; color = kGold; }
    else if (g.bonus) { message = "21!  +1 SCAN"; color = kGold; }
    else if (g.peek) { message = g.charges?"BURN TO DISCARD":"CARD REVEALED"; color = kGold; }
    else if (deal || g.phase==Phase::Shuffle) message = "DEALING...";
    else message = g.MustHit()?"DEALER DRAWS":"DEALER STANDS";
    if (full) {
        t.Caption(398,288,message,color);
        for (float side : {-1.f,1.f}) t.Edge(398+side*198,288,100,2,.6f,color);
    } else {
        t.Text(263,211,message,color);
        for (float side : {-1.f,1.f}) t.Edge(263+side*188,211,101,2,.6f,color);
    }

    const std::string buttons[] = {"1 HIT",std::string(g.peek?"2 BURN x":"2 SCAN x")+std::to_string(g.charges),"3 STAND"};
    for (int i=0; i<3; ++i) {
        const auto b = arcade::CardButton(i,full);
        const unsigned rgb = i==1 ? g.peek?kRed:kGold : 0;
        const bool selected = player && i == g.selected;
        const float a = i==1 && !g.charges ? .36f : player?1.f:.52f;
        t.Frame(b.x,b.y,b.w,b.h,a,rgb);
        if (selected) {
            t.Box(b.x,b.y,b.w-4,b.h-4,.19f,rgb);
            t.Box(b.x,b.y+b.h/2,b.w,5,.95f,rgb);
            for (float side : {-1.f,1.f}) t.Box(b.x+side*(b.w/2-1),b.y,5,b.h,1,rgb);
        }
        t.Legend(b.x,b.y,buttons[i],rgb,a);
    }
    if (full) t.Reply(g,luckyBreak);
    if ((g.phase==Phase::Hit && g.bonus) || (result && g.player.Total()==21) || (scan && g.freeScan)) {
        const float strength = arcade::Fade(age,640);
        for (int i=0; i<12 && strength>0; ++i) {
            const float r = i*.523599f;
            const float x = (scan?deck.x:full?totalX:453.f)+(34+28*(1-strength))*std::cos(r);
            const float y = (scan?deck.y:full?playerY:307.f)+(34+28*(1-strength))*std::sin(r);
            t.Box(x,y,8,3,strength,kGold,r);
        }
    }
    g.feedback.shake.Draw(f,g.now,width,height);
    return f;
}

} // namespace lucky21
