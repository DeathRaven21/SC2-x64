#include "platoon_order_host.h"
#include "catalog_tree.h"
#include "ai_marker.h"
#include "waypoint_graph.h"
#include "skirm_resource.h"
#include "../engineer_build_fixture.h"

namespace engtest {
struct Original : porder::Original {
    Case test;
    aiorders::Data board;
    buildcheck::World occupancy;
    buildcheck::Blueprint building;
    skirmres::Original central,local;
    Brain self;
    marker32::Utility markers{sim};
    rulecatalog::Tree templates;
    U construct[0x34/4]{},maps[3][3]{},head[18]{},node[18]{};
    struct Manager { U pad[0x58/4]{}; platoon32::UnitSet units; } engineers,factories;
    Graph graph;
    Platoon pool;
    U carrier[14]{0x1368974};
    U strategy[0xfc/4]{},base[0xc4/4]{},methods[6]{},spec[0x158/4]{P(methods)},item[0x64/4]{0x138b360};
    U global[0xb0/4]{},economy[0x140/4]{},navTable[13]{},nav=P(navTable);
    U root=0,task=0,builder=units[0].Obj();
    Point site{},goal{};
    Category engineer{};
    static Original& Get() { return *static_cast<Original*>(current); }
    static U __thiscall AsEngineer(void* p) { return Get().test.HasSpec()?P(p):0; }
    static U __thiscall Lookup(void* arg,const char* name) {
        if (!std::strcmp(name,"ENGINEER")) return P(&Get().engineer);
        if (!std::strcmp(name,"TELEPORTATION")) return P(&Get().carriers);
        return LookupSet(arg,name);
    }
    static U __thiscall Parse(void*,Category* out,const char* key) {
        out->Init();
        if (!std::strcmp(key,"TRANSPORTATION -EXPERIMENTAL")) out->Add(33);
        else Check(!std::strcmp(key,"TRANSPORTATION EXPERIMENTAL"));
        return P(out);
    }
    static void __thiscall Abort(void*,bool flag) { Check(!flag); }
    static Point* __thiscall Current(void*,Point* out) { *out=Get().goal;return out; }
    static void Write(U at,Point p) { std::memcpy(reinterpret_cast<void*>(at),&p,12); }
    static void Name(U at,const char* name) { stats32::Init(*reinterpret_cast<stats32::Text*>(at),name); }

    explicit Original(Case c) : porder::Original(Trial{11}),test(c),board(c.t) {
        c.Terrain(board);
        occupancy.Begin(raw,building,board);occupancy.Sync();
        occupancy.terrain.map[4]=occupancy.terrain.map[5]=16;
        self.At(0x34)=army;self.At(0xcc)=sim;self.At(0xd4)=P(strategy);self.At(0xf0)=P(stage);
        Word(army+0x26c)=P(&self);
        Word(army+0x274)=P(economy);
        Word(sim+0x8f0)=P(construct);Word(sim+0x8f4)=markers.obj;Word(sim+0x8f8)=P(global);
        Word(sim+0x920)=400;
        strategy[0x4c/4]=P(&self);strategy[0x7c/4]=central.m;
        Call(0x630580,{0,0,0,0,P(&self)});
        engineer.Init();engineer.Add(32);
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        rules.reply=c.Missing()?0:building.Obj();
        Word(building.Obj())=0x135aef0;Word(building.Obj()+0x5c)=55;
        Word(building.Obj()+0x520)=Bits(c.Energy());Word(building.Obj()+0x524)=Bits(c.Mass());
        Name(P(spec)+8,"construct");Name(P(spec)+0xc8,c.Building());
        spec[0xe8/4]=c.Location();spec[0x12c/4]=Bits(-1.f);
        methods[5]=P(reinterpret_cast<void*>(AsEngineer));
        item[0x48/4]=P(spec);
        platoon.At(0xf8)=P(item);platoon.At(0xfc)=P(base);platoon.At(0x130)=1u<<16;
        base[0x34/4]=P(&self);base[0x44/4]=local.m;base[0xac/4]=Bits(c.Variant()%4==3?1.f:12.f);
        Write(P(base)+0xa0,{8,0,8});
        templates.Add(c.Building(),building.data);templates.Finish(P(construct)+0x24);
        head[0]=head[1]=head[2]=P(node);head[17]=0x101;
        node[0]=node[1]=node[2]=P(head);node[17]=1;
        Name(P(node)+12,c.Building());Name(P(node)+40,"build");
        auto* ids=maps[c.Variant()%3];
        ids[1]=P(head);ids[2]=1;
        construct[6]=P(maps);construct[7]=construct[8]=P(maps+3);
        markers.Put(3,6,3,10,"rally");markers.Put(5,9,3,6,"water");
        base[0x38/4]=P(&factories);base[0x3c/4]=P(&engineers);
        site=c.Goal();global[0x68/4]=P(&site);global[0x6c/4]=global[0x70/4]=P(&site)+12*c.HasPoint();
        Name(types[0].Obj()+8,c.Faction());
        graph.Attach(markers,c.GraphName(),c.Path(),c.Builder(),c.Middle(),c.Goal(),c.Penalty());
        Word(builder+0x358)=c.Amphibious()?6:1;
        if (c.Transit()) {
            pool.Init(world,"ArmyPool","AI","pattern");pool.At(0x34)=sim;
            carriers.Add(33);
            Word(types[0].Obj()+0x7f8)=1;
            Word(types[1].Obj()+0x24c)=Bits(200.f);
            auto u=units[1].Obj();
            Word(u+0x18c)=0;
            carrier[13]=4;Word(u+0x864)=P(carrier);
            Call(0x8421d0,{0,0,0,0,0,0},{pool.Obj(),u});
        }
        Word(builder+0x880)=P(base);
        item[0x60/4]=2;
        goal=c.Builder();Write(builder+0xb0,goal);
        Word(builder+0x18c)=c.Alive()?0:256;
        Word(builder+0x884)=c.Assigned()?P(item):0;
        navTable[8]=P(reinterpret_cast<void*>(Abort));navTable[12]=P(reinterpret_cast<void*>(Current));
        Word(builder+0x858)=P(&nav);
        *reinterpret_cast<unsigned char*>(builder+0x9af)=c.Reachable();
        Word(builder+0x738)=c.Order()?~0u:0;
        for (U r:{0,1}) {
            Word(builder+0x690+0x84+4*r)=Bits(c.Scale(r));
            economy[0x38/4+r]=Bits(c.Held(r));
            for (auto* m:{&local,&central}) {
                m->Add(0,r,.3f,-1.f);m->Credit(100.f,0,r);
            }
        }
        auto& m=c.UseBase()?local:central;
        Call(0x954ce0,{0,0,0,0,builder,m.m},{Bits(c.Reserved(1)),Bits(c.Reserved(0)),0});
        root=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon.Obj()},{root})==root);
        platoon.At(0x100)=root;
    }
    void Begin() {
        Word(root+0x40)=7;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x13853e8 && Word(task+0x28)==root+0x3c);
        // The original constructor leaves the direction untouched until it chooses a site.
        Write(task+0x54,{});
        if (test.Direct()) {
            Word(task+0x24)=test.Kind()==11||test.Kind()==16?2:1;
            platoon32::Assign(task+0x6c,"build");
            Write(task+0x48,site);Write(task+0x60,test.Builder());
            Word(task+0x88)=test.Kind()==17?2:0;
            if (test.Kind()==16) Word(builder+0x318)|=32;
        }
        if (test.Kind()==12) Word(task+0x3c)=2;
        Trace();
    }
    int Phase() const { return Word(task+0x24); }
    void Trace() {
        Value(Phase());Value(Word(task+0x88));Value(Word(task+0x3c));Value(platoon.At(0x130)>>16&255);
        Value(Word(task+0x40)!=0);
        for (U i=0x48;i<0x6c;i+=4) Value(Word(task+i));
        std::printf("[%s][%s] ",platoon32::Text(task+0x6c),platoon32::Text(platoon.Obj()+0xd8));
        Value(self.At(0xc8));Value(item[0x60/4]);Value(Word(builder+0x884)!=0);
        for (auto* manager:{&local,&central})
            for (U r:{0,1}) Value(CallSSE(0x954f00,{0,builder,0,0,manager->m},{r}));
    }
    void Step() {
        Value(Call(0x8cc050,{0,task}));
        auto child=Word(Word(task+12)+16);
        if (test.Transit() && child!=task) {
            if (test.Gate()) {
                Check(Word(child)==0x1387c28 && Word(child+0x4c)==units[1].Obj()+4);
                Value(0x905320);Value(Word(child+0x54));
                for (U i=0x40;i<0x4c;i+=4) Value(Word(child+i));
            } else {
                Check(Word(child)==0x1387bdc && Word(child+0x84)-Word(child+0x80)==4);
                Value(0x904960);
                for (U at:{0x40,0x58}) for (U i=0;i<12;i+=4) Value(Word(child+at+i));
            }
            Value(Call(Word(Word(child)+4),{0,child}));
            Value(Call(0x842110,{platoon.Obj()},{units[1].Obj()}));
            Word(units[1].Obj()+0x18c)=256;
            Call(0x408210,{0,0,0,0,task});
        }
        Trace();
    }
    void Tick() { Call(0x408ec0,{0,P(stage)});Trace(); }
    void Shift() { goal={4,1,4};Write(builder+0xb0,goal); }
    void Close() {
        Call(0x900960,{0,root},{1});platoon.At(0x100)=0;
        U query=self.At(0xd8);
        Call(0x856190,{},{query});Call(0xbbc8a0,{},{query});
        self.At(0xd8)=self.At(0xd4)=self.At(0xf0)=0;
        Word(builder+0x858)=0;engineer.Reset();
        for (U at:{P(spec)+8,P(spec)+0xc8,P(node)+12,P(node)+40,types[0].Obj()+8})
            Call(0x4034a0,{0,at});
    }
};
} // namespace engtest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    Call(0x1083d40);
    int result=engtest::Cases<engtest::Original>(argc>1?std::atoi(argv[1]):256);
    porder::Finish();
    return result;
}
