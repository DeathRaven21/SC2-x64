#include "ai_brain_lua.h"
#include "catalog_tree.h"
#include "skirm_resource.h"
#include "spatial_entities.h"
#include "influence_map.h"
#include "../skirmturn_fixture.h"

namespace skirmturn {
using aibrain32::Check;
using influence32::Word;
struct Original : influence32::Map {
    static inline Original* current;
    Trial t;
    aibrain32::Sim sim;
    spatial32::Space space{192,96};
    skirmres::Original resources;
    U arms[2][0x320/4]{},brains[2][0xf8/4]{},members[2]{P(arms[0]),P(arms[1])};
    U ages[3]{0,193,97},terrain[6]{P(ages),0,0,0,192,96};
    U methods[80]{},reconVt[5]{},recon=P(reconVt),calls=0;
    U team[14]{},plan[0xfc/4]{},bases[3][0xc4/4]{},manager[0x80/4]{};
    U deposit[5]{5,5,7,7,1},leader=1,scouts[2][7]{};
    U events[0x5c/4]{},event[2][0xb8/4]{},eventPtr[2]{P(event[0]),P(event[1])};
    category32::Category category{};
    rulecatalog::Tree map;
    static U __thiscall GetRecon(void*) { return P(&current->recon); }
    static U __thiscall Visibility(void*,const float* pos,U mask) {
        return Visible(pos[0],pos[2],mask,current->sim.data[0x920/4]);
    }
    static U __thiscall Lookup(void*,const char* key) {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return P(&current->category);
    }
    static U __thiscall Parse(void*,category32::Category* result,const char* key) {
        Check(!std::strcmp(key,"FACTORY"));
        ++current->calls;
        result->Init();
        result->helper=P(&current->sim.rules);
        return P(result);
    }
    U Bucket(U type) { return Call(0x936b50,{0,0,P(&type),0,0,P(events)+0x24}); }
    explicit Original(Trial test) : t(test) {
        current=this;
        Word(0x18ca52c)=P(&sim);
        sim.data[0x8d0/4]=P(terrain);
        sim.data[0x928/4]=P(&space);
        sim.data[0x938/4]=P(members);
        sim.data[0x93c/4]=sim.data[0x940/4]=P(members+2);
        Call(0xb7f3f0,{P(&sim)+0x58});
        category.Init();category.helper=P(&sim.rules);
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        std::memcpy(methods,reinterpret_cast<const void*>(0x137c9bc),sizeof(methods));
        methods[8]=P(reinterpret_cast<void*>(GetRecon));
        reconVt[4]=P(reinterpret_cast<void*>(Visibility));
        for (U j=0;j<2;++j) {
            arms[j][0]=P(methods);
            arms[j][2]=j;
            arms[j][0x268/4]=P(&sim);
            arms[j][0x26c/4]=P(brains[j]);
            brains[j][0x34/4]=members[j];
            brains[j][0xcc/4]=P(&sim);
        }
        arms[0][0x1ec/4]=Bits(80);arms[0][0x1f0/4]=Bits(48);
        for (U off:{0xe0,0x100,0x120}) Call(0x402ec0,{0,members[1]+off});
        U result[3]{};
        Call(0x404650,{0,0,0,0,1,P(result)},{members[1]+0x100});
        Call(0x404650,{0,0,0,0,0,P(result)},{members[1]+0x120});
        Init(P(&sim),members[1]);
        brains[1][0xd4/4]=P(plan);
        plan[0x4c/4]=manager[0x18/4]=P(brains[1]);
        plan[0x60/4]=P(events);
        plan[0x74/4]=P(team);
        plan[0x7c/4]=resources.m;
        Check(Call(0x9355c0,{},{P(events)})==P(events));
        for (U j=0;j<2;++j) {
            U b=Bucket(3+j);
            Word(b+4)=P(eventPtr+j);Word(b+8)=Word(b+12)=P(eventPtr+j+1);
        }
        team[1]=P(&leader);team[2]=team[3]=team[1]+4;
        team[4]=t.Leader();team[5]=~0u;
        Point target=t.Target();
        std::memcpy(plan+0xb8/4,&target,sizeof(target));
        plan[0xa0/4]=t.TargetCounter();
        plan[0xa4/4]=t.LeaderCounter();
        plan[0xa8/4]=t.DangerCounter();
        plan[0x94/4]=P(scouts);
        plan[0x98/4]=P(scouts+t.Scouts());
        for (U j=0;j<2;++j) {
            Point p=t.Position(j);
            std::memcpy(scouts[j]+4,&p,sizeof(p));
        }
        for (U j=0;j<t.Bases();++j) {
            auto& b=bases[j];
            b[0x34/4]=P(brains[1]);
            b[0x38/4]=P(manager);
            b[0x68/4]=t.Active(j);
            b[0x70/4]=Bits(.5f);
            if (t.Deposit(j)) { b[0x84/4]=P(deposit); b[0x88/4]=b[0x8c/4]=P(deposit+5); }
            b[0x90/4]=b[0x94/4]=1;
            Point p=t.Position(j);
            std::memcpy(b+0xa0/4,&p,sizeof(p));
            map.Add(keys[j],b);
        }
        map.Finish(P(plan)+0x54);
    }
    ~Original() {
        team[1]=team[2]=team[3]=0;
        Call(0x976d00,{0,0,0,0,P(team)});
        for (U j=0;j<2;++j) {
            U b=Bucket(3+j);
            Word(b+4)=Word(b+8)=Word(b+12)=0;
        }
        Call(0x9357b0,{},{P(events)});
        Reset();
        for (U off:{0xe0,0x100,0x120}) Call(0x402df0,{0,members[1]+off});
        category.Reset();
        Word(0x18ca52c)=0;
        current=nullptr;
    }
    void Tick(U tick) {
        sim.data[0x920/4]=tick;
        event[0][2]=event[1][2]=0;
        Show(Call(0x9607f0,{0,P(plan)+0x34}));
        Show(plan[0xa0/4]);Show(plan[0xa4/4]);Show(plan[0xa8/4]);
        Show(team[4]);Show(team[5]);Show((team[12]-team[11])/32);
        Show(event[0][2]);Show(event[1][2]);Show(calls);
        Show(plan[0xb8/4]);Show(plan[0xbc/4]);Show(plan[0xc0/4]);
        for (U j=0;j<t.Scouts();++j) { Show(scouts[j][1]);Show(scouts[j][2]);Show(scouts[j][3]); }
        for (U j=0;j<3;++j) {
            auto p=t.Position(j);
            for (U flag:{1,2,8,3}) Show(Call(0x960900,{P(plan)},{Bits(p.x),Bits(p.y),Bits(p.z),flag}));
            Show(Call(0x960900,{P(plan)},{Bits(p.x),Bits(p.y+1),Bits(p.z),1}));
        }
        for (U j=0;j<t.Bases();++j) {
            Show(bases[j][0x68/4]);Show(bases[j][0x90/4]);Show(bases[j][0x94/4]);
        }
    }
};
} // namespace skirmturn

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    spatial32::Prepare();
    Call(0x107e6d0);Call(0x107e6b0);
    return skirmturn::Run<skirmturn::Original>(argc,argv);
}
