#pragma once
#include "skirm_setup.h"
#include "influence_map.h"
#include "../skirmclear_fixture.h"

namespace expansion {
using namespace aibrain32;
struct Original : bases32::World {
    U others[2][0x320/4]{},brains[2][0xf8/4]{},managers[2][0xfc/4]{},otherBases[2][0xc4/4]{};
    U members[3]{P(army),P(others[0]),P(others[1])},indexes[3]{0,1,2},team[4]{0,P(indexes)};
    U plan[0x100/4]{},our[3]{},spec[0x94/4]{},action[0x28/4]{};
    rulecatalog::Tree maps[2];
    influence32::Map threat;
    std::uint8_t cells[side*side]{};
    U grid[4]{side|(side<<16),0,0,P(cells)},link=P(grid),holders[6]{};
    static inline std::uint16_t flat[(side+1)*(side+1)]{};
    U heights[3]{P(flat),side+1,side+1},terrain[6]{P(heights),0,0,0,side,side};

    explicit Original(Trial t) {
        blueprint32::Run(vm,"brain={} other={}");
        brain.Attach(vm,"brain");
        army[0x26c/4]=P(&brain);
        team[2]=team[3]=P(indexes+t.TeamCount());
        plan[0xc4/4]=Bits(t.Range());
        strategy[0x50/4]=P(plan);
        strategy[0x74/4]=P(team);
        std::memcpy(strategy+0xb8/4,&previous,12);
        sim.data[0x8d0/4]=P(terrain);
        sim.data[0x938/4]=P(members);
        sim.data[0x93c/4]=sim.data[0x940/4]=P(members+3);
        for (auto& p:holders) p=P(&link);
        grids[1]=P(holders); grids[2]=grids[3]=P(holders+6);
        for (U j=0;j<3;++j) {
            Point s=t.Start(j);
            Word(members[j]+0x1ec)=Bits(s.x); Word(members[j]+0x1f0)=Bits(s.z);
            Word(members[j]+0x1e8)=t.Dead(j);
        }
        for (U j=0;j<2;++j) {
            others[j][0]=0x137c9bc;
            others[j][0x268/4]=P(&sim);
            others[j][0x26c/4]=P(brains[j]);
            brains[j][0xd4/4]=t.Brain(j) ? P(managers[j]):0;
            maps[j].Add("peer",otherBases[j]);
            maps[j].Finish(P(managers[j])+0x54);
            std::memcpy(otherBases[j]+0xa0/4,&peers[j],12);
            otherBases[j][0x68/4]=t.PeerActive(j);
        }
        for (U j=0;j<3;++j) {
            auto p=own[j];
            our[j]=Call(0x9609d0,{0,P(names[j])},{P(strategy),Bits(p.x),Bits(p.y),Bits(p.z),Bits(85.f)});
            Check(our[j] && our[j]==Base(names[j]));
            Word(our[j]+0x68)=t.Active(j);
        }
        resources[1]=P(ore);
        resources[2]=resources[3]=P(ore+t.Ore());
        threat.Init(P(&sim),P(army));
        for (U j=0;j<threat.raw[1];++j) threat.ScoresAt(j,2).observed[0]=short(t.Score(j));
        action[0]=0x138ab04; action[1]=P(&brain); action[0x24/4]=P(spec);
    }
    ~Original() { threat.Reset(); }
    void Nearest(Point p) {
        Value(Call(0x960cf0,{},{P(strategy),P(&p)})&255);
        U n=Call(0x9638c0,{P(strategy)},{Bits(p.x),Bits(p.y),Bits(p.z)});
        U a=Call(0x9774c0,{},{P(team),P(army),P(&p)});
        for (U j=0;j<3;++j) if (n==our[j]) Value(j+1);
        Value(a==P(otherBases[0]) ? 4:a==P(otherBases[1]) ? 5:0);
    }
    void Mark(U kind,Point p) { markers.Put(kind,p.x,p.y,p.z,"point"); }
    void Markers() {
        U out[4]{};
        Check(Call(0x9617b0,{0,P(strategy)},{P(out)})==P(out));
        Value((out[2]-out[1])/12);
        for (U p=out[1];p<out[2];p+=12) Show(*reinterpret_cast<Point*>(p));
        if (out[1]) Call(0xbbc8a0,{},{out[1]});
    }
    void Sort(std::vector<Point> v,bool weighted,int budget) {
        if (v.empty()) return;
        if (v.size()<=32 || !budget) {
            auto copy=v;
            U first=P(copy.data()),last=first+12*v.size(),map=P(strategy)+0x54;
            if (weighted) {
                if (!budget) Call(0x96fa40,{},{first,last,map,P(strategy)});
                Call(budget ? 0x96faa0:0x96fa80,{},{first,last,map,P(strategy)});
            } else {
                if (!budget) Call(0x96fde0,{},{first,last,map});
                Call(budget ? 0x96fe40:0x96fe20,{},{first,last,map});
            }
            if (!budget) {
                auto heap=v;
                U begin=P(heap.data()),finish=begin+12*heap.size();
                if (weighted) {
                    Call(0x972e90,{},{begin,finish,map,P(strategy)});
                    for (U it=finish;it>begin;it-=12) Call(0x974d60,{},{begin,it,map,P(strategy)});
                } else {
                    Call(0x9731c0,{},{begin,finish,map});
                    for (U it=finish;it>begin;it-=12) {
                        bool direct=it>begin+12 && ((it-begin)/12)%2;
                        Call(direct?0x975ff0:0x974f80,{},{begin,it,map});
                    }
                }
                Check(!std::memcmp(heap.data(),copy.data(),12*v.size()));
            }
            U start=P(v.data()),end=start+12*v.size();
            if (weighted) Call(0x96dc80,{},{start,end,U(budget),map,P(strategy)});
            else Call(0x96ddf0,{},{start,end,U(budget),map});
            Check(!std::memcmp(copy.data(),v.data(),12*v.size()));
            for (auto p:v) Show(p);
            return;
        }
        U first=P(v.data()),last=first+12*v.size();
        if (weighted) Call(0x96dc80,{},{first,last,U(budget),P(strategy)+0x54,P(strategy)});
        else Call(0x96ddf0,{},{first,last,U(budget),P(strategy)+0x54});
        for (auto p:v) Show(p);
    }
    void Clear() {
        spec[0x64/4]=3;
        Call(0x934e20,{},{P(action)});
        Show(*reinterpret_cast<Point*>(strategy+0xb8/4));
    }
};
} // namespace expansion
