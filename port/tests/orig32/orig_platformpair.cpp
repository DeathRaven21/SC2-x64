#include "unit_archive.h"
#include "unit_motion_archive.h"
#include "navwave_driver.h"
#include "height_map.h"
#include "../platformpair_fixture.h"
#include <vector>

namespace platformpair {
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
    terrain32::Map heights{768,768};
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
        map[4]=map[5]=768;
        std::fill_n(heights.Data(),heights.Width()*heights.Height(),std::uint16_t(base*128.f));
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        for (U layer:{0u,1u}) {
            U costs=Word(Call(0xb4dbb0,{768,768},{P(&manager),layer}));
            std::memset(reinterpret_cast<void*>(Word(Word(costs)+12)),1,768*768);
        }
        Call(0xb4db90,{P(&manager)});
        U personality=P(armyData)+0x178;
        Word(personality)='a'|('i'<<8);
        Word(personality+16)=2;
        Word(personality+20)=15;
        U b=P(blueprint);
        Word(b+0xb0)=Word(b+0xb8)=Bits(1.f);
        Word(b+0x874)=Bits(1.8f);
        Word(b+0x878)=Bits(1.5f);
        Word(b+0x870)=Bits(3.f);
        Word(b+0x760)=Bits(4.f);
        Word(b+0x79c)=Bits(270.f);
        Word(b+0x754)=Word(b+0x758)=Bits(10.f);
    }
    ~Original() {
        Call(0xb42900,{0,0,0,0,0,P(&planner)});
        Call(0xb4db50,{0,0,0,0,0,P(&manager)});
        Word(0x18ca52c)=0;
    }
    void Roots(U a,bool reading) {
        Bind(a,reading);
        U ref[]{P(armyData),Lookup(0x1558c08)};
        if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
        else Call(0xb67050,{P(ref),0,0,0,0,a});
    }
    U Make(bool product,const Case& d) {
        U p=Call(0xefe00e,{},{0x9b8});
        std::memset(reinterpret_cast<void*>(p),0,0x9b8);
        Check(Call(0x795480,{},{p,sim})==p);
        Word(p+0x198)=product?productId:factoryId;
        Word(p+0x19c)=P(blueprint);
        Word(p+0x1b0)=P(armyData);
        Word(p+0x1e0)=0;
        Word(p+0x154)=1;
        Word(p+0x358)=1;
        float pose[]{1,0,0,0,d.x,product?124.633255f:base,product?d.z:479.f};
        std::memcpy(&Word(p+0xa0),pose,28);
        if (product) {
            U m=Word(p+0x758)=Call(0xefe00e,{},{0x1e8});
            std::memset(reinterpret_cast<void*>(m),0,0x1e8);
            Check(Call(0x7b21a0,{m})==m);
            Word(m)=p;
            Byte(m+0x90)=1;
            if (d.attachedMotion) {
                Word(m+0x78)=1;                         // MotionState::Attached
                Word(p+0x318)|=0x4000;                 // UNITSTATE_Attached
            }
        }
        return p;
    }
    void Save(FILE* file,U i) {
        Case d(i);
        U b=P(blueprint);
        Word(b+0x7d8)=P(deck);
        Word(b+0x7dc)=Word(b+0x7e0)=P(deck+(d.withPlatform?12:0));
        U pair[]{Make(false,d),Make(true,d)};
        U parent=pair[0]+8,child=pair[1]+8;
        // Entity archive records contain a raw child vector and weak parent.
        // Use the same vector and weak field helpers as orig_entityser.
        Call(0x664000,{child+0x1ec,parent});
        U v=parent+0x1dc,index=Call(Slot(Lookup(0x154e190),6),{0,Lookup(0x154e190)});
        Call(Slot(index,2),{0,index},{v,1});
        Word(Word(v+4))=child;
        U m=Word(pair[1]+0x758);
        if (d.hadLink) Call(0x664000,{m+0x120,pair[0]});
        {
            Writer out(file);
            Roots(P(&out),false);
            for (U j=0;j<2;++j) {
                U ref[]{pair[d.Root(j)],unit},owner[2]{};
                Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(ref),2,P(owner)});
            }
        }
        Check(Call(0x75f1f0,{0,child},{parent,0,0})&255);
        for (U j:{1u,0u}) {
            Word(pair[j]+0x1b0)=0;
            Drop(pair[j]);
        }
    }
    void Load(FILE* file,U i) {
        Case d(i);
        U pair[2]{};
        {
            Reader in(file);
            Roots(P(&in),true);
            for (U j=0;j<2;++j) {
                U owner[2]{};
                U info=Call(0xb66610,{},{P(&in),P(owner)});
                Check(Word(info) && Word(info+4)==unit);
                Word(info+16)=2;
                pair[d.Root(j)]=Word(info);
            }
        }
        U factory=pair[0],product=pair[1];
        U m=Word(product+0x758);
        Check(Word(factory+0x198)==factoryId && Word(product+0x198)==productId);
        Check(!Word(factory+0x758) && m && Word(product+0x768));
        Check(Word(Word(product+0x768)+0xac));
        Check(Word(product+8+0x1ec)==factory+12 && Word(Word(factory+8+0x1e0))==product+8);
        Check(bool(Word(factory+0x76c))==d.withPlatform);
        auto linked=[&] {
            U owner=Word(m+0x120);
            Check(!owner || owner==factory+4);
            return owner!=0;
        };
        Check(Word(m+0x78)==U(d.attachedMotion));
        Check(bool(Word(product+0x318)&0x4000)==d.attachedMotion);
        Check(!vm.Run(observer));
        scripttask32::Attach(vm,product+8,"product");
        bool prior=linked();
        Check(Call(0x79eaf0,{0,product+8},{factory+8,1,0})&255);
        Check(!Word(product+8+0x1ec) && !Word(m+0x78) && !(Word(product+0x318)&0x4000));
        Check(!vm.Run(VerifyEvent(d.attachedMotion)) && !vm.Top());
        bool detached=linked();
        float pose[]{1,0,0,0,d.x,124.633255f,d.z},before[7]{};
        std::memcpy(before,pose,sizeof pose);
        Call(0x7bc260,{},{m,P(pose),P(before)});
        Report(i,prior,detached,pose[5],linked());
        Call(0x798d70,{0,0,0,0,product});
        if (d.withPlatform) Check(Call(0x83c300,{0,0,P(broadphase.data()),0,factory})&255);
        for (U j:{1u,0u}) {
            Word(pair[j]+0x1b0)=0;
            Drop(pair[j]);
        }
    }
};
} // namespace platformpair
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    navwave::Setup();
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    motion32::RegisterEnums();
    for (unsigned f:{0x107da50,0x107a720,0x107a760,0x107a7b0,0x106df00,0x106df40,0x106df60,0x106dfc0,
                     0x106dfe0,0x106e020,0x106e060,0x106e080,0x106e0c0,0x106e400,0xb661b0}) Call(f);
    int rc=entityser::Run<platformpair::Original>(argc>1?std::atoi(argv[1]):32);
    motion32::FinishMotion();
    unitarchive32::FinishUnit();
    return rc;
}
