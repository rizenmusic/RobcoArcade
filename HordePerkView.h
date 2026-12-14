#pragma once

#include "HordePerkArt.h"

namespace horde::perks {

// The fight is frozen. Use its tile pools for a self-contained selection
// screen, so neither a dense wave nor a recoil shake can affect the cards.
inline void Draw(arcade::Frame& frame, const Game& g, float width, float height, bool pad)
{
    const float sx=width/kWidth, sy=height/kHeight;
    const int count=std::clamp(g.perkChoiceCount,3,kMaxPerkChoices);
    const unsigned age=g.now-g.perkOpenedAt;
    arcade::Painter p{frame};
    p.beams=count*iconBeams; // Confirmation mark follows the four independent icon ranges.
    const auto rect = [&](float x, float y, float w, float h, float light, float depth, unsigned color=0) {
        p.AddBox({true,x*sx,y*sy,w*sx,h*sy,1,light,color,0,depth});
    };
    const auto text = [&](float x, float y, const std::string& s, float w, float h, float light,
                          unsigned color=0, bool back=false) {
        arcade::Glyph glyph{true,x*sx,y*sy,1,light,s,color,3,{w*sx,h*sy}};
        if (back) p.AddBack(glyph);
        else p.AddFront(glyph);
    };

    // Small type sits at depth 1. Keep the opaque card stock and tabs below it.
    rect(460,315,920,630,-.966f,.2f);
    p.AddLabel({true,width/2,92*sy,1,"CHOOSE A PERK"});
    for (float side : {-1.f,1.f}) {
        rect(460+side*300,92,230,2,-.60f,.4f);
        rect(460+side*173,92,6,6,.18f,.4f);
    }

    for (int i=0; i<count; ++i) {
        const auto c=CardLayout(i,count,g.perkLift[i],age);
        const Perk perk=g.perkChoices[i];
        const auto& spec=SpecOf(perk);
        const bool selected=i==g.perkSelected;
        const float closing=g.perkConfirming ? 1-arcade::Fade(g.now-g.perkConfirmedAt,kConfirmMs) : 0.f;
        const float x=c.x, y=c.y+std::round((selected ? -8 : 26)*closing*closing), top=y-c.h/2;
        const float edge=selected ? 0.f : -.48f;
        const unsigned trim=selected ? gold : 0;
        constexpr float bw=2.f;
        const float flash=selected && g.perkConfirming ? .17f*(1-closing) : 0.f;
        rect(x,y,c.w,c.h,selected ? -.88f+flash : -.927f,.35f);
        rect(x,y+111,c.w-2,120,selected ? -.83f : -.895f,.40f);
        for (float side : {-1.f,1.f}) {
            rect(x+side*c.w/2,y,bw,c.h,edge,.5f,trim);
            rect(x,y+side*c.h/2,c.w+bw,bw,edge,.5f,trim);
            const float rail=c.w/2-68;
            rect(x+side*(48+rail/2),y+51,rail,2,selected ? -.25f : -.54f,.65f);
            if (selected) for (float end : {-1.f,1.f}) {
                rect(x+side*(c.w/2-8),y+end*c.h/2,17,4,.35f,.6f,trim);
                rect(x+side*c.w/2,y+end*(c.h/2-8),4,17,.35f,.6f,trim);
            }
        }

        rect(x,top,54,8,-.966f,.70f);
        rect(x,top,42,30,selected ? 0.f : -.36f,.8f,trim);
        if (selected && g.perkConfirming) {
            ++p.back; // Leave this number's slot empty while the check is visible.
            const float u=(std::min)(sx,sy);
            p.AddBeam({true,x*sx-7*u,top*sy+3*u,12*u,4*u,kPi/4,1,-.98f,0,1.2f});
            p.AddBeam({true,x*sx+3*u,top*sy-u,22*u,4*u,-kPi/4,1,-.98f,0,1.2f});
        } else text(x,top,std::to_string(i+1),28,26,-.95f,0,true);
        const auto tier=spec.tier==PerkTier::Tier2 ? "TIER II" : spec.tier==PerkTier::Synergy ? "SYNERGY" : "TIER I";
        text(x,y+51,tier,84,21,selected ? .06f : -.12f,trim,true);

        const float inner=c.w-24;
        text(x,y-125,spec.name,inner,28,selected ? .78f : .42f);
        text(x,y+91,spec.line1,inner,24,selected ? .54f : .24f);
        text(x,y+127,spec.line2,inner,24,selected ? .24f : -.02f);

        Icon(frame,i,perk,x*sx,(y-33)*sy,(std::min)(sx,sy),selected,age);
    }

    const char* hint=pad ? "D-PAD / LB-RB + [A] TO SELECT"
                         : count==4 ? "[1-4] / CLICK  //  ARROWS + SPACE" : "[1-3] / CLICK  //  ARROWS + SPACE";
    if (g.perkConfirming) text(460,574,"PERK ACQUIRED",260,26,.2f,gold);
    else text(460,574,hint,840,26,.14f);
    text(460,43,"LEVEL "+std::to_string(g.perkLevel),180,25,.06f,gold);
    if (!pad && !g.perkConfirming) {
        for (float side : {-1.f,1.f}) {
            rect(g.aim.x+side*9,g.aim.y,10,5,-1,3);
            rect(g.aim.x,g.aim.y+side*9,5,10,-1,3);
            rect(g.aim.x+side*9,g.aim.y,7,3,.88f,4);
            rect(g.aim.x,g.aim.y+side*9,3,7,.88f,4);
        }
    }
}

} // namespace horde::perks
