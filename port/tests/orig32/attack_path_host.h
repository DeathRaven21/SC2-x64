#pragma once
#include "cmdr_host.h"
#include "influence_map.h"
#include "spatial_entities.h"
#include "waypoint_graph.h"
#include "../attack_path_fixture.h"

namespace attackPath {
using namespace platoon32;
struct Original : cmdr::Original {
    Case scene;
    Platoon pool;
    U transport[14]{0x1368974};
    std::uint16_t elevation[stride*stride]{};
    MapData grids;
    struct Grid {
        std::uint16_t w=width,h=width;
        U pad=0,origin=0;
        const std::uint8_t* values;
        explicit Grid(const std::uint8_t* p):values(p) {}
    } region{grids.region},cost{grids.cost};
    U r=P(&region),c=P(&cost),ptrs[16]{},paths[5]{0,P(ptrs),P(ptrs+8),P(ptrs+8),P(ptrs+16)},address=P(paths);
    marker32::Utility utility{sim};
    Graph graph;
    U team[14]{},owner[0x320/4]{},foe[0x320/4]{0x137c9bc,0,1};
    U armies[3]{0,P(foe),P(owner)},bit=3;
    struct Alert {
        U army;
        Point p;
        U expiry;
        float priority,amount;
        U air;
    } alerts[36]{};
    influence32::Map influence;
    U visibility[21]{},recon=P(visibility);
    spatial32::Space space{width,width};
    static U __thiscall Seen(U obj,U) { return obj; }
    explicit Original(Case t) : cmdr::Original({4}),scene(t) {
        grids.Fill(t,elevation);
        heights[0]=P(elevation);heights[1]=heights[2]=stride;
        map[4]=map[5]=width;map[0x1534/4]=1;map[0x1538/4]=Bits(4.f);
        *reinterpret_cast<std::uint8_t*>(0x18ca50d)=1;
        std::memcpy(owner,world.army,sizeof(world.army));
        army=P(owner);
        brain[0x34/4]=army;brain[0x38/4]=t.Enemy()?P(foe):0;
        platoon.At(0x128)=army;Word(actor+0x1b0)=army;
        owner[0x128/4]=P(&bit);owner[0x12c/4]=P(&bit)+4;
        owner[0x270/4]=P(&recon);
        visibility[19]=P(reinterpret_cast<void*>(Seen));
        Word(sim+0x938)=P(armies);Word(sim+0x93c)=Word(sim+0x940)=P(armies+3);
        Word(sim+0x928)=P(&space);
        stats32::Init(At(P(brain)+0x5c),t.Victory());
        Word(sim+0x8f4)=utility.obj;
        utility.words[9]=Bits(graphWeight);
        graph.Attach(utility,t.GraphName(),t.Graph(),firstNode,middle,lastNode,0.f);
        Word(sim+0x92c)=P(&address);
        for (U i=0;i<8;++i) { ptrs[i]=P(&r);ptrs[i+8]=P(&c); }
        strategy[0x74/4]=P(team);
        auto p=t.Expansion();
        std::memcpy(strategy+0xb8/4,&p,12);
        float origin[]{1,2,3},record[]{4,5,6,7,8,9};
        std::memcpy(strategy+0xd4/4,origin,12);
        Call(0x968310,{P(strategy)+0xc4},{P(record)});
        for (int j=0;j<t.Marks();++j) {
            auto mark=t.Mark(j);
            utility.Put(t.Kind(j),mark.x,mark.y,mark.z,"spot");
        }
        for (int j=0;j<t.Alerts();++j)
            alerts[j]={t.Source(j),t.Mark(j),t.Expiry(j),t.Priority(j),t.Magnitude(j),t.AntiAir(j)};
        team[11]=P(alerts);team[12]=team[13]=P(alerts+t.Alerts());
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&start,12);
        Word(actor+0x358)=t.Movement();Word(actor+0x35c)=t.Path();
        Word(types[0].Obj()+0x3fc)=t.Air();
        Word(types[0].Obj()+0x418)=t.Land();
        Word(types[0].Obj()+0x260)=Bits(t.Guard());
        Word(types[0].Obj()+0x7f8)=~0u;
        if (t.AvailableCarrier()) {
            Word(types[0].Obj()+0x7f8)=1;
            U ferry=units[4].Obj();
            transport[13]=2;
            Word(ferry+0x18c)=0;Word(ferry+0x864)=P(transport);
            Word(ferry+0x1b0)=army;
            carriers.Add(36);
            pool.Init(world,"ArmyPool","AI","pattern");
            pool.At(0x34)=sim;pool.At(0x128)=army;
            owner[0x2c4/4]=world.army[0x2c4/4];
            Call(0x8421d0,{},{pool.Obj(),ferry});
        }
        influence.Init(sim,army);
        for (int i=0;i<16;++i) for (int a=0;a<2;++a)
            for (int k=0;k<10;++k) influence.ScoresAt(i,a).observed[k]=t.Score(i,a,k);
        if (t.EnemyCommander()) {
            auto enemy=units[1].Entity();
            Word(enemy+0x1a8)=P(foe);Word(enemy+0x184)=0;Word(enemy+0x14c)=1;
            std::memcpy(reinterpret_cast<void*>(enemy+0xa8),&goal,12);
            empty.Add(33);
            Point bounds[]={{goal.x-.25f,goal.y-.25f,goal.z-.25f},{goal.x+.25f,goal.y+.25f,goal.z+.25f}};
            auto v=goal;
            space.Add(enemy,0x100);space.Update(enemy,&v,bounds);
        }
    }
    ~Original() {
        if (scene.EnemyCommander()) space.Remove(units[1].Entity());
        stats32::Take(At(P(brain)+0x5c));
        if (strategy[0xc8/4]) Call(0xefe003,{},{strategy[0xc8/4]});
        influence.Reset();
        army=P(world.army);platoon.At(0x128)=army;
        brain[0x34/4]=army;Word(actor+0x1b0)=army;
    }
    void Compare() {
        Point seed{-1,-2,-3};
        U vector[4]{};
        Call(0x691600,{P(vector)},{P(&seed)});
        Call(0x9639f0,{},{P(strategy),platoon.Obj(),P(vector)});
        Value((vector[2]-vector[1])/12);
        for (U p=vector[1];p<vector[2];p+=4) Value(Word(p));
        Call(0xefe003,{},{vector[1]});
        Value(utility.words[9]);
        if (scene.Graph()) for (auto& node:graph.node) {
            Value(node[27]);Value(node[28]);Value(node[29]&255);
        }
        Value((team[12]-team[11])/32);
        for (int i=0;i<3;++i) Value(strategy[0xd4/4+i]);
        Value((strategy[0xcc/4]-strategy[0xc8/4])/24);
        for (U p=strategy[0xc8/4];p<strategy[0xcc/4];p+=4) Value(Word(p));
        Close();
    }
};
} // namespace attackPath
