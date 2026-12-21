#pragma once
#include "entity_spawn.h"
#include "blueprint.h"
#include "../damagearea_fixture.h"

namespace damagearea {
using namespace spawn32;
struct Army {
    U vt=0,pad=0,index=0,space[61]{},first=0,unused=0,begin=0,end=0,bits=0;
    U methods[22]{},stats[8]{},p=P(stats);
    static U __thiscall Stats(Army* self) { return self->p; }
    void Init(U i) {
        index=i;
        vt=P(methods);methods[21]=P(reinterpret_cast<void*>(Stats));
        begin=P(&bits);end=begin+4;
        Call(0x811880,{0,0,0,0,p});
        Call(0x811920,{0,0,0,0,p+0x14});
    }
    ~Army() {
        Call(0x811950,{p+0x14});
        Call(0x63da00,{0,stats[1]},{1});
    }
};
struct Rules {
    U vt,methods[51]{},category[8]{},bits=8;
    static U __thiscall Lookup(Rules* self,const char* name) {
        Check(!std::strcmp(name,"NOSPLASHDAMAGE"));
        return P(self->category);
    }
    Rules() : vt(P(methods)) {
        methods[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    script32::State vm;
    spatial32::Space space{32,32};
    spatial32::List<spatial32::Hit,4> hits;
    U data[0xb20/4]{},sim=P(data),spheres[n][8]{},bp[32]{};
    unit32::Entity objects[n];
    Army armies[2];Rules rules;
    U Obj(U i) { return i<n ? objects[i].Obj():0; }
    Original() {
        Call(0x1066630);
        Word(sim+0x8dc)=P(vm.wrapper);Word(sim+0x928)=P(&space);
        Word(sim+0x8cc)=P(&rules);bp[0x5c/4]=3;
        Check(Call(0x868e40,{sim})==sim+0xabc);
        Word(sim+0xac0)=Call(0x8679b0);
        blueprint32::Run(vm,setup);
        armies[0].Init(0);armies[1].Init(1);
        for (U i=0;i<n;++i) {
            U e=Obj(i);
            Call(0x4fb060,{},{e});unit32::SetupEntity(e);
            Word(e+0x190)=i+1;Word(e+0x1a4)=sim;
            if (i==7) Word(e+0x194)=P(bp);
            scripttask32::Attach(vm,e,("e"+std::to_string(i)).c_str());
            space.Add(e,Flags(i));
        }
    }
    ~Original() {
        Call(0x867770,{sim+0xabc});
        for (U i=0;i<n;++i) {
            space.Remove(Obj(i));
            Call(0x4fb400,{},{Obj(i)});
        }
    }
    void Configure(const Scene& scene) {
        for (U j=0;j<2;++j) armies[j].bits=(scene.mask>>(6+2*j))&3;
        for (U j=0;j<n;++j) {
            U e=Obj(j);
            auto& s=scene.shapes[j];
            Vec extent{s.radius,s.radius,s.radius},zero{};
            gpg::AxisAlignedBox box{s.center-extent,s.center+extent};
            Call(0x531110,{0,P(&s),P(&zero)},{P(spheres[j])});
            Word(e+0x1d4)=j==13 ? 0:P(spheres[j]);
            Word(e+0x1a8)=j%5 ? P(armies+(j&1)):0;
            Word(e+0x184)=j==2 && (scene.mask&16) ? 0x100:0;
            std::memcpy(&Word(e+0x24c),&box,sizeof box);
            space.Update(e,&s.center,&box);
        }
        Call(0x867b10,{0,0,0,0,sim+0xabc});
        for (U j:{22,23,23,24,25,13}) Call(0x8ad270,{},{sim,Obj(j)});
        if (scene.mask&32) Call(0x8ad250,{sim},{Obj(23)});
        Check(Word(sim+0xac4)==(scene.mask&32?4u:6u));
        blueprint32::Run(vm,"result=''");
    }
    void Step(const Scene& s) {
        Configure(s);
        U buf[0x8c/4]{},d=P(buf);
        Word(d+0x34)=s.method;
        if (s.source<3) Call(0x664000,{d+0x38,Obj(s.source)});
        Call(0x664000,{d+0x40,Obj(2)});
        Word(d+0x48)=Bits(s.inner);Word(d+0x4c)=Bits(s.outer);
        std::memcpy(&Word(d+0x50),&s.origin,12);Word(d+0x5c)=Bits(s.amount);
        SetText(d+0x60,"splash");
        Word(d+0x7c)=U(s.friendly)|(U(s.neutral)<<8)|(U(s.self)<<16);
        Call(0x83e360,{0,d+0x48,0,0,P(&hits)},{P(&space),d+0x50});
        for (auto& h:hits)
            std::printf("%u:%u:%x ",Word(h.entity+0x190),h.type,Bits(h.value));
        // Avoid the uninitialized x86 absorption word at 0x864724 only
        // for nonpositive filled splashes. Native tests also cover those.
        if (s.method==1 && s.amount<=0) Call(0x867b10,{0,0,0,0,sim+0xabc});
        U count=Call(0x8653a0,{0,0,d,0,sim});
        std::printf("%u [%s]\n",count,blueprint32::Result(vm).c_str());
        Call(0x664000,{d+0x38,0});
        Call(0x664000,{d+0x40,0});
        Call(0x4034a0,{0,d+0x60});
        Check(!vm.Top() && !taskcounts32::Count(0x72b770));
    }
};
} // namespace damagearea
