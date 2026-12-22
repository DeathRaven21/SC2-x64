#include "skirm_grid.h"
#include "ai_marker.h"
#include "skirm_resource.h"
#include "catalog_tree.h"
#include "skirmish_types.h"
#include "influence_map.h"
#include "../aicondposition_fixture.h"

namespace aicondposition {
using namespace aibrain32;
using placement::Bits;
struct Original : skirmgrid::Original {
    marker32::Utility markers{P(&sim)};
    rulecatalog::Tree templates,bases,counts[3];
    U construction[0x34/4]{},strategy[0xfc/4]{},methods[6]{},item[0x158/4]{P(methods)};
    U points[maxPoints][0x30/4]{},list[maxPoints]{},pool[0x130/4]{},poolList[1]{P(pool)};
    U squad[0x5c/4]{},squads[1]{P(squad)},member=0,parsed=0;
    alignas(8) U status[0x118/4]{};
    stats32::Text ids[2]{};
    U armies[6]{};
    influence32::Map influence;
    static stats32::Text& Text(U* address) { return *reinterpret_cast<stats32::Text*>(address); }
    static U __thiscall Engineer(U* p) { return p[1] ? P(p):0; }
    static U __thiscall Parse(void* rules,category32::Category* cat,const char* key) {
        Check(!std::strcmp(key,"STRUCTURE"));
        ++static_cast<Original*>(current)->parsed;
        cat->Init();cat->helper=P(rules);cat->Add(32);
        return P(cat);
    }
    static U __thiscall Category(void* rules,const char* key) {
        if (!std::strcmp(key,"TRANSPORTATION")) return P(&current->structures);
        return Lookup(rules,key);
    }
    Original() {
        U heights[3]{0,129,129},terrain[6]{P(heights),0,0,0,128,128};
        sides[0][0x268/4]=P(&sim);
        sim.data[0x8d0/4]=P(terrain);
        sim.data[0x8dc/4]=P(vm.wrapper);
        sim.data[0x938/4]=P(armies);
        sim.data[0x93c/4]=sim.data[0x940/4]=P(armies+6);
        influence.Init(P(&sim),P(sides));
        sim.data[0x8d0/4]=0;
        sim.data[0x8f0/4]=P(construction);
        sim.data[0x8f4/4]=markers.obj;
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Category));
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        markers.Put(4,6,1,6,"sea");
        markers.Put(4,11,2,8,"bay");
        templates.Add("factory",target.data);
        templates.Finish(P(construction)+0x24);
        bases.Add("base",base);
        bases.Finish(P(strategy)+0x54);
        self.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&self);
        Call(0x630580,{0,0,0,0,P(&self)});
        Call(0x928380,{0,0,0,0,P(status)});
        stats32::Init(Text(status+0xf0/4),"base");
        status[0x10c/4]=P(item);
        methods[5]=P(reinterpret_cast<void*>(Engineer));
        stats32::Init(Text(item+2),"worker");
        stats32::Init(Text(item+0xc8/4),"factory");
        stats32::Init(Text(item+0x110/4),"STRUCTURE");
        stats32::Init(ids[0],"wall");
        stats32::Init(ids[1],"extra");
        stats32::Init(Text(pool+0xa0/4),"ArmyPool");
        for (U i=0;i<3;++i) counts[i].Add("wall",reinterpret_cast<void*>(i));
        pool[0x38/4]=P(squads);pool[0x3c/4]=P(squads+1);
        squad[2]=P(&member);
        member=units[1].Entity();
    }
    ~Original() {
        self.At(0xd4)=0;
        U q=self.At(0xd8);
        Call(0x856190,{},{q});
        Call(0xbbc8a0,{},{q});
        self.At(0xd8)=0;
        Call(0x927b40,{P(status)});
        for (auto* p:{item+2,item+0xc8/4,item+0x110/4,pool+0xa0/4}) stats32::Take(Text(p));
        for (auto& name:ids) stats32::Take(name);
        influence.Reset();
    }
    void Prepare(Trial t) {
        parsed=0;
        influence.ScoresAt(0,1).observed[0]=std::int16_t(t.threat());
        sim.data[0x920/4]=t.tick();
        auto& army=sides[0];
        army[0x1ec/4]=Bits(7);
        army[0x1f0/4]=Bits(6);
        army[0x1f4/4]=t.rush();
        army[0x1f8/4]=Bits(t.radius());
        army[0x2c0/4]=P(poolList);
        army[0x2c4/4]=army[0x2c8/4]=P(poolList+int(t.pool()));
        squad[3]=P(&member)+4*t.transport();
        Word(builders[0].Obj()+0x18c)=!t.live() ? 256:0;
        Word(builders[0].Obj()+0x35c)=t.moveType();
        item[1]=t.allowItem();
        item[0xe8/4]=t.location();
        item[0xec/4]=t.relative();
        item[0xf0/4]=t.i%2;
        item[0xf4/4]=t.jump();
        item[0xf8/4]=t.step();
        item[0xfc/4]=t.i%3;
        item[0x100/4]=0;
        item[0x104/4]=t.rings();
        item[0x108/4]=U(t.minThreat());
        item[0x10c/4]=U(t.maxThreat());
        item[0x12c/4]=Bits(t.category());
        item[0x130/4]=U(t.minCount());
        item[0x134/4]=U(t.maxCount());
        item[0x138/4]=2;
        item[0x140/4]=P(ids);
        item[0x144/4]=item[0x148/4]=P(ids+2*t.checkWalls());
        item[0x14c/4]=t.i%4;
        item[0x150/4]=t.i%2;
        strategy[0x68/4]=P(list);
        strategy[0x6c/4]=strategy[0x70/4]=P(list+t.count());
        for (U j=0;j<t.count();++j) {
            auto& point=points[j];
            auto pos=t.point(j);
            std::memcpy(point+4,&pos,12);
            point[7]=t.occupied(j);
            counts[t.walls(j)].Finish(P(point)+4);
            list[j]=P(point);
        }
    }
    V Build(Trial t) {
        V out{},p=t.origin();
        Check(Call(0x91e9a0,{},{P(base),P(&out),builders[0].Obj(),P(item),
                    Bits(p.x),Bits(p.y),Bits(p.z)})==P(&out));
        return out;
    }
    V Defense(Trial t) {
        V out{},p=t.origin();
        Check(Call(0x966750,{},{P(strategy),P(&out),P(item),
                    Bits(p.x),Bits(p.y),Bits(p.z)})==P(&out));
        return out;
    }
    bool Evaluate(Trial t,U kind) {
        status[0xe8/4]=reinterpret_cast<skirmish32::Condition*>(status+2)->kind=kind;
        return Call(0x928c50,{},{P(status),P(&self),t.builder() ? builders[0].Obj():0})&255;
    }
    void Trace() {
        U q=self.At(0xd8);
        U n=(Word(q+0x18)-Word(q+0x14))/12;
        std::printf(" %u.%u.%u.%u",n,(Word(q+0x28)-Word(q+0x24))/32,(Word(g+0x5c)-Word(g+0x58))/36,parsed);
        skirmgrid::Points(reinterpret_cast<const V*>(Word(q+0x14)),n);
    }
    void ShowOrder(Trial t) {
        U hash=0;
        for (U i=0;i<t.count();++i) {
            U p=list[i];
            hash=hash*173u+(p-P(points))/sizeof(points[0])+1000u*((Word(p+0x28)-Word(p+0x24))/12);
        }
        std::printf(" %08x",hash);
    }
    void End(Trial t) {
        ShowOrder(t);
        if (t.count()>32) {
            auto p=t.origin();
            U heap[maxPoints]{};
            std::memcpy(heap,list,4*t.count());
            Call(0x973d60,{},{P(heap),P(heap+t.count()),P(&p)});
            Call(0x973db0,{},{P(heap),P(heap+t.count()),P(&p)});
            Call(0x96e210,{},{P(list),P(list+t.count()),0,P(&p)});
            if (std::memcmp(list,heap,4*t.count())) std::abort();
            ShowOrder(t);
        }
        for (U i=0;i<t.count();++i) Call(0x713cf0,{0,0,0,0,list[i]+0x20});
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x106d0c0);
    aibrain32::Describe();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(skirmres::Log));
    return aicondposition::Cases<aicondposition::Original>(argc,argv);
}
