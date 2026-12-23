#include "unit_archive.h"
#include "unit_motion_archive.h"
#include "navwave_driver.h"
#include "height_map.h"
#include "../carrierpair_fixture.h"
#include <algorithm>
#include <vector>

namespace carrierpair {
using namespace bvser32;
using nav32::Byte;
inline U Bits(float v) {
    U raw;
    std::memcpy(&raw,&v,4);
    return raw;
}

struct Original : unitarchive32::World {
    // A pre-registered CArmyImpl supplies the real AI personality check.
    U armyData[0x320/4]{0x137c9bc,0,1};
    std::vector<U> broadphase=std::vector<U>(0x50180/4);
    U manager=0,planner=0;
    U cargoBlueprint[0x900/4]{};
    terrain32::Map heights{896,896};
    U map[0x1578/4]{P(&heights)};
    Original() {
        Word(0x18ca52c)=sim;
        Word(0x18ca514)=1;
        Byte(0x18ca50d)=0;
        Call(0xb58b20,{0,P(broadphase.data())+0x38});
        std::memcpy(broadphase.data(),&space,sizeof(space));
        Word(sim+0x928)=P(broadphase.data());
        Word(sim+0x92c)=P(&manager);
        Word(sim+0x930)=P(&planner);
        Call(0xb428a0,{0,0,0,0,P(&planner)});
        Word(sim+0x8d0)=P(map);
        map[4]=map[5]=896;
        std::fill_n(heights.Data(),heights.Width()*heights.Height(),std::uint16_t(base*128.f));
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        for (U layer=0;layer<6;++layer) {
            U costs=Word(Call(0xb4dbb0,{896,896},{P(&manager),layer}));
            std::memset(reinterpret_cast<void*>(Word(Word(costs)+12)),1,896*896);
        }
        Call(0xb4db90,{P(&manager)});
        U personality=P(armyData)+0x178;
        Word(personality)='a'|('i'<<8);
        Word(personality+16)=2;
        Word(personality+20)=15;
        U b=P(blueprint);
        Word(b+0xb0)=Word(b+0xb8)=Bits(1.f);
        Word(b+0x874)=Bits(7.5f);
        Word(b+0x878)=Bits(1.5f);
        Word(b+0x870)=Bits(3.f);
        Word(b+0x760)=Bits(3.f);
        Word(b+0x79c)=Bits(270.f);
        Word(b+0x754)=Word(b+0x758)=Bits(10.f);
        Word(b+0x7b8)=2;
        Byte(b+0x7bc)=Byte(b+0x7c0)=1;
        std::memcpy(cargoBlueprint,blueprint,sizeof blueprint);
        b=P(cargoBlueprint);
        Word(b+0x874)=Bits(1.5f);
        Word(b+0x334)=Bits(15.f);
        Word(b+0x360)=Bits(1.f);
    }
    ~Original() {
        Call(0xb42900,{0,0,0,0,0,P(&planner)});
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});
        Word(0x18ca52c)=0;
    }
    void Roots(U a,bool reading) {
        Bind(a,reading);
        U air[]{P(cargoBlueprint),bp};
        if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(air)});
        else Call(0xb67050,{P(air),0,0,0,0,a});
        U ref[]{P(armyData),Lookup(0x1558c08)};
        if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,a});
    }
    U Make(U j,const Case& d) {
        U p=Call(0xefe00e,{},{0x9b8});
        std::memset(reinterpret_cast<void*>(p),0,0x9b8);
        Check(Call(0x795480,{},{p,sim})==p);
        Word(p+0x198)=Id(j);
        Word(p+0x19c)=P(j?cargoBlueprint:blueprint);
        Word(p+0x1b0)=P(armyData);
        Word(p+0x1e0)=j?5:0;                              // cargo SetCollisionTestType('None')
        Word(p+0x154)=j?d.layer:8;
        Word(p+0x358)=j?2:3;
        Byte(p+0x9af)=bool(j);
        float pose[]{qw,0,qy,0,x,base+(j?1.f:0.f),z};
        std::memcpy(&Word(p+0xa0),pose,sizeof pose);
        U m=Word(p+0x758)=Call(0xefe00e,{},{0x1e8});
        std::memset(reinterpret_cast<void*>(m),0,0x1e8);
        Check(Call(0x7b21a0,{m})==m);
        Word(m)=p;
        Byte(m+0x90)=1;
        if (j) {
            Word(m+0x78)=1;                              // MotionState::Attached
            Word(p+0x318)|=0x4000;                      // UNITSTATE_Attached
        }
        return p;
    }
    void Finish(U* units,U count,bool loaded) {
        for (U j=1;j<count;++j) Check(Call(0x75f1f0,{0,units[j]+8},{units[0]+8,0,0})&255);
        for (U j=count;j-->0;) {
            if (loaded) Call(0x798d70,{0,0,0,0,units[j]});
            Word(units[j]+0x1b0)=0;
            Drop(units[j]);
        }
    }
    void Save(FILE* file,U i) {
        Case d(i);
        U units[limit]{};
        for (U j=0;j<d.count;++j) units[j]=Make(j,d);
        U parent=units[0]+8;
        U v=parent+0x1dc,index=Call(Slot(Lookup(0x154e190),6),{0,Lookup(0x154e190)});
        Call(Slot(index,2),{0,index},{v,d.count-1});
        for (U j=1;j<d.count;++j) {
            U child=units[j]+8;
            Call(0x664000,{child+0x1ec,parent});
            Call(0x664000,{units[j]+0x77c,units[0]});
            Word(Word(v+4)+(j-1)*4)=child;
        }
        {
            Writer out(file);
            Roots(P(&out),false);
            for (U j=0;j<d.count;++j) {
                U ref[]{units[d.Root(j)],unit},owner[2]{};
                Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(ref),2,P(owner)});
            }
        }
        Finish(units,d.count,false);
    }
    void Load(FILE* file,U i) {
        Case d(i);
        U units[limit]{};
        {
            Reader in(file);
            Roots(P(&in),true);
            for (U j=0;j<d.count;++j) {
                U owner[2]{};
                U info=Call(0xb66610,{},{P(&in),P(owner)});
                Check(Word(info) && Word(info+4)==unit);
                Word(info+16)=2;
                units[d.Root(j)]=Word(info);
            }
        }
        std::printf("case %u before",i);
        auto agents=[&] {
            for (U j=0;j<d.count;++j) {
                U p=units[j],a=Word(p+0x768),m=Word(p+0x758);
                Check(Word(p+0x198)==Id(j) && a && m && Word(m+0x78)==bool(j));
                Check(bool(Word(p+0x318)&0x4000)==bool(j) && bool(Byte(p+0x9af))==bool(j));
                Check(Word(p+0x154)==(j?d.layer:8) && Word(p+0x358)==(j?2:3));
                if (j) {
                    Check(Word(p+8+0x1ec)==units[0]+12 && Word(p+0x77c)==units[0]+4);
                    Check(Word(Word(units[0]+8+0x1e0)+(j-1)*4)==p+8);
                }
                Agent(j,Word(a+0x28),Word(a+0xc2)&65535,Word(Word(a+8)),
                      Word(a+0xc),Word(a+0x10),Word(a+0x2c),Word(a+0x30),
                      Word(a+0x3c),Word(a+0x88),Word(a+0x8c));
            }
        };
        agents();
        if (d.unregisterCargo)
            for (U j=1;j<d.count;++j) Call(0xb429b0,{Word(units[j]+0x768)});
        Call(0xb42330,{planner},{Bits(.1f)});
        std::printf(" after");
        agents();
        std::puts("");
        U a=Word(units[0]+0x768);
        StepCheck(d,Word(a+0x88),Word(a+0x8c));
        Finish(units,d.count,true);
    }
};
} // namespace carrierpair
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    navwave::Setup();
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    motion32::RegisterEnums();
    for (unsigned f:{0x107da50,0x107a720,0x107a760,0x107a7b0,0x106df00,0x106df40,0x106df60,0x106dfc0,
                     0x106dfe0,0x106e020,0x106e060,0x106e080,0x106e0c0,0x106e400,0xb661b0}) Call(f);
    int rc=entityser::Run<carrierpair::Original>(argc>1?std::atoi(argv[1]):16);
    motion32::FinishMotion();
    unitarchive32::FinishUnit();
    return rc;
}
