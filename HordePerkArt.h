#pragma once

#include "FeralHorde.h"
#include <initializer_list>

namespace horde::perks {

constexpr unsigned gold = 0xFFCE70;
constexpr int iconBeams = 40;
static_assert(iconBeams*kMaxPerkChoices + 2 <= arcade::kBeams);

// Icons use the same solid, rotatable tiles as the rest of the terminal.
// Coordinates are relative to the centre of the illustration. Scale both
// axes together so distances, angles and line weights survive letterboxing.
struct Pen {
    arcade::Painter paint;
    float cx, cy, scale;
    bool selected;
    unsigned age;

    enum Ink { main, detail, accent };

    void Bar(float x, float y, float w, float h, Ink ink=main, float angle=0) {
        // Keep strokes opaque so overlapping joins stay as dim as the rest of the icon.
        const float white = ink==detail ? -.44f : ink==accent ? (selected ? -.06f : -.08f)
                                                               : (selected ? -.10f : -.22f);
        const float depth = ink==detail ? 1.8f : ink==accent ? 2.2f : 2.f;
        const unsigned rgb = selected && ink==accent ? gold : 0;
        paint.AddBeam({true,cx+x*scale,cy+y*scale,w*scale,h*scale,angle,1,white,rgb,depth});
    }

    void Line(Point a, Point b, Ink ink=main, float weight=4, float start=.5f, float end=.5f) {
        const float dx=b.x-a.x, dy=b.y-a.y;
        const float length=std::hypot(dx,dy);
        if (length==0) return;
        const float offset=(end-start)*weight/(2*length);
        Bar((a.x+b.x)/2+dx*offset,(a.y+b.y)/2+dy*offset,length+weight*(start+end),weight,ink,std::atan2(dy,dx));
    }

    // Extend each stroke to the outer corner of the join. Limit acute tips
    // so the small lightning bolts and chevrons keep their silhouettes.
    static float Join(Point a, Point b, Point c) {
        const float x=b.x-a.x, y=b.y-a.y, u=c.x-b.x, v=c.y-b.y;
        const float denom=std::hypot(x,y)*std::hypot(u,v)+x*u+y*v;
        return denom<=0 ? .5f : (std::min)(.5f,.5f*std::abs(x*v-y*u)/denom);
    }

    void Path(std::initializer_list<Point> points, Ink ink=main, float weight=4) {
        if (points.size()<2) return;
        const auto first=points.begin(), last=points.end()-1;
        const bool loop=first->x==last->x && first->y==last->y;
        const float cap=loop ? Join(last[-1],*first,first[1]) : .5f;
        float start=cap;
        for (auto it=first+1; it<=last; ++it) {
            const float end=it==last ? cap : Join(it[-1],*it,it[1]);
            Line(it[-1],*it,ink,weight,start,end);
            start=end;
        }
    }

    void Ring(float x, float y, float r, Ink ink=main, int n=16) {
        const float step=2*kPi/n;
        const float d=r*std::cos(step/2), length=2*r*std::sin(step/2)+4*std::tan(step/2)+.5f;
        for (int i=0;i<n;++i) {
            const float a=i*step;
            Bar(x+d*std::cos(a),y+d*std::sin(a),length,4,ink,a+kPi/2);
        }
    }

    void Plus(float x, float y, float size) {
        Bar(x,y,size,size*.32f,accent);
        Bar(x,y,size*.32f,size,accent);
    }

    void Bolt(float x, float y, float k) {
        Path({{x+5*k,y-17*k},{x-7*k,y},{x+7*k,y},{x-5*k,y+17*k}},accent,5);
    }

    void Eyes(float gap, float y) {
        const bool blink=selected && age%2900>=2760;
        for (float s : {-1.f,1.f}) Bar(s*gap,y,blink?11.f:6.f,blink?3.f:11.f,accent);
    }

    void Radiation(float r) {
        Bar(0,0,r*.52f,r*.52f,accent,kPi/4);
        for (int i=-1;i<=1;++i) {
            const float a=i*2*kPi/3;
            for (float offset : {-.32f,0.f,.32f}) {
                const float angle=a+offset;
                Bar(-r*std::sin(angle),r*std::cos(angle),r*.50f,r*.88f,main,angle);
            }
        }
    }

    void Draw(Perk perk) {
        const float wave=selected ? std::sin((age%1800)*(2*kPi/1800)) : 0.f;
        switch (perk) {
        case Perk::TravelLight:
            // High-top sneaker and a trailing wing.
            Path({{-24,-16},{-24,-23},{-2,-23},{17,2},{36,8},{40,16},{40,24},{-24,24},{-24,8}});
            Bar(8,15,64,4,detail);
            for (float i : {0.f,1.f}) Bar(6*i,-11+8*i,10,4,accent,-.65f);
            Path({{-13,4},{-28,4},{-42,-10},{-13,-10}});
            break;
        case Perk::JetDash:
            Bar(20,-32,13,13,accent);
            Path({{-20,-6},{-10,-18},{10,-18},{-5,6},{12,14},{6,34}},main,6);
            Path({{7,-13},{20,-2},{33,-8}},main,5);
            Path({{-5,6},{-17,22},{-35,22}},main,6);
            Bar(-32,7,20+wave*4,4,detail);
            Bar(-34,-18,14-wave*4,4,detail);
            break;
        case Perk::RadChild:
            Ring(0,0,38,detail,20);
            Radiation(18);
            break;
        case Perk::RapidReload:
            for (float s : {-1.f,1.f}) {
                Path({{-34*s,-6*s},{-34*s,-17*s},{-19*s,-32*s},{17*s,-32*s},{30*s,-19*s}});
                Path({{30*s,-32*s},{30*s,-19*s},{17*s,-19*s}});
            }
            for (float s : {-1.f,0.f,1.f}) Bar(s*11,0,6,23,accent,.2f);
            break;
        case Perk::Finesse:
            for (float s : {-1.f,1.f})
                Path({{-40,2},{-17,2+s*20},{17,2+s*20},{40,2}});
            Ring(0,2,12,accent,12);
            Bar(0,2,6,6,accent);
            for (float s : {-1.f,0.f,1.f}) Bar(s*19,-32,4,9,detail,s*.44f);
            break;
        case Perk::BloodyMess:
        case Perk::Ghoulish: {
            const bool ghoul=perk==Perk::Ghoulish;
            for (float s : {-1.f,1.f}) {
                Path({{0,-30},{s*15,-30},{s*26,-19},{s*26,6},{s*16,12},{s*16,28},{0,28}});
                Bar(s*11,-5,11,ghoul?5.f:10.f,accent,ghoul ? -s*.4f : 0.f);
                Bar(s*5,23,4,11);
                if (!ghoul) for (float t : {-1.f,1.f}) Bar(s*37,t*18,11,4,detail,s*t*.64f);
            }
            if (ghoul) Plus(0,10,13);
            else Bar(0,8,6,6,main,kPi/4);
            break;
        }
        case Perk::PiercingStrike:
            for (float s : {-1.f,1.f}) for (float t : {-1.f,1.f})
                Line({s*13+2*t,-10*t},{s*13+8*t,-32*t});
            Bar(-1,0,78,5,accent);
            Path({{25,-12},{39,0},{25,12}},accent,5);
            break;
        case Perk::StoppingPower:
            for (float x : {-34.f,-12.f})
                Path({{x,-21},{x+20,0},{x,21}},main,7);
            Bar(21,0,6,60,accent);
            for (float s : {-1.f,0.f,1.f}) Bar(37,16*s,10,4,detail,.48f*s);
            break;
        case Perk::EdeMyLove:
        case Perk::ArcLink: {
            const bool link=perk==Perk::ArcLink;
            const float y=wave*2+2;
            Ring(0,y,link?21.f:27.f,main,12);
            Bar(0,y,link?12.f:16.f,link?12.f:16.f,accent,kPi/4);
            for (float s : {-1.f,1.f}) {
                Line({s*(link?12.f:15.f),y-(link?16.f:22.f)},{s*23,y-34},main,3);
                if (link) Bolt(s*37,y,.83f);
                else {
                    Bar(33*s,y,6,16);
                    Line({s*14,y+23},{s*19,y+30},detail);
                }
            }
            break;
        }
        case Perk::BooneOverwatch:
            // Beret, pin and a pair of sunglasses.
            Path({{-32,-10},{-26,-23},{6,-34},{27,-30},{34,-20},{25,-10},{-32,-10}});
            Bar(15,-21,8,8,accent,kPi/4);
            Bar(0,2,53,4);
            for (float s : {-1.f,1.f}) {
                Bar(s*22,-4,4,10,detail);
                Bar(s*14,8,19,12);
                Path({{s*22,14},{s*21,19},{s*9,31},{0,31}},detail);
            }
            break;
        case Perk::TeslaCoil:
            Bar(0,-21,32,10);
            Bar(0,3,5,44,detail);
            for (float y : {-8.f,3.f,14.f}) Bar(0,y,29,4);
            Bar(0,28,44,6);
            for (float s : {-1.f,1.f}) Bolt(s*32,-13+2*wave,.82f);
            break;
        case Perk::Toughness:
            for (float s : {-1.f,1.f})
                Path({{0,-16},{s*11,-30},{s*24,-30},{s*24,-14},{s*31,-5},{s*27,29},{0,29}});
            Plus(0,6,24);
            break;
        case Perk::ForceField:
        case Perk::EmpCapacitor:
            for (float s : {-1.f,1.f})
                Path({{0,-35},{s*31,-24},{s*28,10},{s*18,24},{0,36}});
            if (perk==Perk::EmpCapacitor) Bolt(0,0,1.1f);
            else {
                for (float s : {-1.f,1.f}) Path({{s*18,-13},{s*16,6},{0,20}},detail,3);
                Bar(0,-5,14,14,accent,kPi/4);
            }
            break;
        case Perk::ChemResistant:
            Bar(0,-32,30,5);
            for (float s : {-1.f,1.f})
                Path({{s*10,-31},{s*10,-12},{s*30,18},{s*24,30},{0,30}});
            Bar(0,-4,30,3,detail);
            Plus(0,13,19);
            break;
        case Perk::Cannibal:
            // Heart with a bite taken out of the right edge.
            Path({{20,13},{0,33},{-33,0},{-33,-17},{-22,-28},{-10,-28},{0,-18},
                  {10,-28},{22,-28},{33,-17},{33,-9},{20,-9},{14,1},{20,13}});
            Plus(-7,-2,18);
            break;
        case Perk::FickleLuck:
            Path({{-22,-30},{22,-30},{30,-22},{30,22},{22,30},{-22,30},{-30,22},{-30,-22},{-22,-30}});
            for (float s : {-1.f,1.f}) for (float t : {-1.f,1.f}) Bar(15*s,15*t,8,8);
            Bar(0,0,10,10,accent,kPi/4);
            break;
        case Perk::Victor:
        case Perk::Mk2Os: {
            const bool mk=perk==Perk::Mk2Os;
            Path({{-30,-16},{30,-16},{30,20},{-30,20},{-30,-16}});
            for (float s : {-1.f,1.f}) {
                Bar(s*37,2,6,16);
                if (mk) {
                    Bar(s*12,-4,15,5,accent,-s*.38f);
                    Line({0,34},{s*15,27},detail);
                } else {
                    Path({{0,-30},{s*16,-35},{s*21,-17}});
                    Line({0,12},{s*8,9},main,3);
                }
            }
            if (mk) {
                Bar(0,10,16,4);
                for (float s : {-1.f,1.f}) Bar(6*s,-27,6,10);
            } else {
                Bar(0,-16,84,5);
                Eyes(12,-3);
                Bar(0,30,12,13,detail);
            }
            break;
        }
        case Perk::Boomers:
            for (float s : {-1.f,1.f}) {
                Path({{0,-34},{s*6,-24},{s*6,-14},{s*37,1},{s*37,6},{s*6,1},{s*3,14}});
                Bar(s*22,24,5,15,accent);
            }
            Bar(0,14,22,4);
            Bar(0,31,5,10,accent);
            break;
        case Perk::CryoAura:
        case Perk::NuclearWinter: {
            const bool winter=perk==Perk::NuclearWinter;
            for (int i=0;i<6;++i) {
                const float a=i*kPi/3, x=std::sin(a), y=std::cos(a);
                const float start=winter?24.f:6.f;
                Line({x*start,y*start},{x*38,y*38});
                for (float s : {-1.f,1.f})
                    Line({x*24,y*24},{x*31+y*s*8,y*31-x*s*8},main,3);
            }
            if (winter) Radiation(12);
            else Bar(0,0,12,12,accent,kPi/4);
            break;
        }
        case Perk::Commando:
            Bar(0,2,76,5);
            for (float s : {-1.f,1.f}) {
                Path({{0,-30},{s*15,-30},{s*27,-18},{s*31,1}});
                Path({{s*23,4},{s*23,15},{s*11,28},{0,28}},detail);
            }
            Bar(0,-14,11,11,accent,kPi/4);
            Bar(0,12,25,5);
            break;
        case Perk::MineLayer:
        case Perk::MineDash:
        case Perk::DemolitionExpert:
            Path({{-34,21},{-34,10},{-23,0},{23,0},{34,10},{34,21},{-34,21}});
            Bar(0,-6,22,8);
            Bar(0,11,12,5,accent);
            if (perk==Perk::MineDash) {
                Bar(-15,-23,34,4,detail);
                Path({{5,-32},{16,-23},{5,-14}},accent,5);
                Path({{22,-32},{33,-23},{22,-14}},accent,5);
            } else if (perk==Perk::DemolitionExpert) {
                Path({{-30,-11},{-25,-26},{-12,-18},{0,-34},{12,-18},{25,-26},{30,-11}},accent);
            } else {
                for (float s : {-1.f,0.f,1.f}) Bar(20*s,-23+6*std::abs(s),4,12,accent,.7f*s);
            }
            break;
        case Perk::RammingDash:
            for (float s : {-1.f,1.f}) {
                Path({{0,-16},{s*16,-16},{s*22,-6},{s*13,24},{0,24}});
                Path({{s*21,-8},{s*35,-15},{s*39,-30}});
                Bar(9*s,1,9,5,accent,-s*.45f);
                Bar(5*s,15,4,5);
            }
            break;
        case Perk::MonocyteBreeder:
            Path({{-30,0},{-30,-14},{-18,-26},{-9,-26},{0,-17},{9,-26},{18,-26},{30,-14},{30,0}});
            Path({{-18,14},{0,32},{18,14}});
            Path({{-38,6},{-12,6},{-5,-6},{4,13},{11,2},{36,2}},accent);
            break;
        case Perk::HairTrigger:
            Ring(0,4,28);
            Bar(0,-34,19,5);
            Bar(0,-29,5,8);
            Bar(23,-19,10,5,detail,kPi/4);
            Line({0,4},{12,-10},accent,5);
            Bar(0,4,9,9,accent);
            break;
        case Perk::BoomerArtillery:
            Line({0,5},{32,-27},accent,7);
            Line({-4,-7},{8,-19},detail);
            Path({{-21,20},{-35,1},{-15,10},{-18,-4},{0,14},{21,3},{15,15},{34,12},{23,21}});
            Bar(0,31,63,4,detail);
            break;
        case Perk::Spotter:
            for (float s : {-1.f,1.f}) {
                Ring(s*20,10,17,main,12);
                Path({{s*35,1},{s*23,-25},{s*9,-25},{s*4,1}});
                Bar(s*20,10,8,8,accent,kPi/4);
            }
            Bar(0,-12,14,5);
            break;
        case Perk::ShrapnelChain:
            for (float s : {-1.f,1.f}) {
                Path({{s*2,s*10},{s*9,s*17},{s*31,-s*5},{s*13,-s*23},{-s*7,-s*3}},main);
                Line({s*21,s*21},{s*28,s*28},detail);
                Bar(s*8,s*30,4,10,detail);
            }
            Line({-9,9},{9,-9},accent,5);
            break;
        case Perk::SuperSlam:
            Path({{-23,-12},{-23,3},{-10,17},{12,17},{25,0},{25,-10},{16,-10},{9,0}});
            for (float x : {-21.f,-10.f,1.f,12.f}) Bar(x,-17,8,19);
            for (float s : {-1.f,1.f}) {
                Line({s*26,16},{s*35,9},accent);
                Bar(30*s,28,17,4,accent);
            }
            Bar(0,28,28,4,accent);
            break;
        case Perk::BulletStorm:
            for (float s : {-1.f,0.f,1.f}) {
                const float x=37-std::abs(s)*15, y=s*21;
                Line({x-55,y},{x-4,y},main,5);
                Path({{x-9,y-8},{x,y},{x-9,y+8}},accent,5);
            }
            break;
        case Perk::Count: break;
        }
    }
};

inline void Icon(arcade::Frame& frame, int index, Perk perk, float cx, float cy,
                 float scale, bool selected, unsigned age)
{
    Pen pen{{frame},cx,cy,scale,selected,age};
    pen.paint.beams=index*iconBeams;
    pen.Draw(perk);
}

} // namespace horde::perks
