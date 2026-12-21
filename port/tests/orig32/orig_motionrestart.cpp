#include "unit_archive.h"
#include "unit_motion_archive.h"
#include "navwave_driver.h"
#include "height_map.h"
#include "../motionrestart_fixture.h"
#include <vector>

namespace motionrestart {
using namespace bvser32;
using nav32::Byte;

struct Original : unitarchive32::World {
    // A pre-registered CArmyImpl supplies the real AI personality check.
    U armyData[0x320/4]{0x137c9bc,0,1};
    std::vector<U> broadphase=std::vector<U>(0x50180/4);
    U manager=0,planner=0;
    terrain32::Map heights{768,512};
    U map[0x1578/4]{P(&heights)};
    Original() {
        Word(0x18ca52c)=sim;
        Word(0x18ca514)=0;
        Byte(0x18ca50d)=0;
        Call(0xb58b20,{0,P(broadphase.data())+0x38});
        std::memcpy(broadphase.data(),&space,sizeof(space));
        Word(sim+0x928)=P(broadphase.data());
        Word(sim+0x92c)=P(&manager);
        Word(sim+0x930)=P(&planner);
        Call(0xb428a0,{0,0,0,0,P(&planner)});
        Word(sim+0x8d0)=P(map);
        Call(0xb4dae0,{0,0,0,0,P(&manager)});
        U costs=Word(Call(0xb4dbb0,{512,768},{P(&manager),0}));
        std::memset(reinterpret_cast<void*>(Word(Word(costs)+12)),1,512*768);
        Call(0xb4db90,{P(&manager)});
        U personality=P(armyData)+0x178;
        Word(personality)='a'|('i'<<8);
        Word(personality+16)=2;
        Word(personality+20)=15;
        U b=P(blueprint);
        Word(b+0x874)=Bits(1.1f);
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
    U Make(U i) {
        Sample d(i);
        U p=Call(0xefe00e,{},{0x9b8});
        std::memset(reinterpret_cast<void*>(p),0,0x9b8);
        Check(Call(0x795480,{},{p,sim})==p);
        Word(p+0x198)=d.id;
        Word(p+0x19c)=P(blueprint);
        Word(p+0x1b0)=P(armyData);
        Word(p+0x1e0)=i%6;
        Word(p+0x154)=1;
        Word(p+0x358)=1;
        Byte(p+0x18d)=d.killed;
        float pose[]{d.w,0,d.y,0,d.x,20,d.z};
        std::memcpy(&Word(p+0xa0),pose,28);
        U m=Word(p+0x758)=Call(0xefe00e,{},{0x1e8});
        std::memset(reinterpret_cast<void*>(m),0,0x1e8);
        Check(Call(0x7b21a0,{m})==m);
        Word(m)=p;
        Word(m+0x30)=Bits(d.vx);Word(m+0x34)=Bits(d.vy);Word(m+0x38)=Bits(d.vz);
        std::memcpy(&Word(m+0x3c),d.previous,12);
        U out[6]{0,0,0,0,0,1};
        Call(0x6616b0,{0,0,0,0,0,P(out)});
        U n=Word(p+0x858)=out[0];
        Word(n+0x58)=p;Word(n+0x5c)=~0u;
        Word(n+0x60)=d.active ? 2 : 0;
        Word(n+0x6c)=Bits(d.goalX);Word(n+0x70)=Bits(20);Word(n+0x74)=Bits(d.goalZ);
        Word(n+0x78)=U(d.goalX)|(U(d.goalZ)<<16);
        Word(n+0x7c)=1;
        if (!d.killed) {
            Call(0x7989f0,{p});
            U a=Word(p+0x768);
            Check(a!=0);
            Word(a+0x3c)=Bits(d.speed);
            Word(a+0x58)=Bits(d.fx);Word(a+0x5c)=Bits(d.fz);
            Word(a+0x88)=Bits(d.vx);
            Word(a+0x8c)=Bits(d.vz);
            if (i>=16) { Word(a+0x90)=Bits(d.vx);Word(a+0x94)=Bits(d.vz); }
            if (d.active) Call(0x6611b0,{0,n},{1});
        }
        return p;
    }
    static U Agent(U p) { return Word(p+0x768); }
    static U SlotAt(U p) {
        U a=Agent(p),group=Word(Word(a+0x44));
        return Word(group+0x84)+64*Word(a+0x48);
    }
    // At the boundary of the complete Unit loads call the original command
    // grouping operation with the same participant list as the live game.
    void Group(U* batch,bool seed) {
        U cmd[0x160/4]{},c=P(cmd),members[8]{};
        for (U j=0;j<8;++j) members[j]=batch[commandOrder[j]]+8;
        Word(c+0x100)=P(members);
        Word(c+0x104)=P(members+8);
        Byte(c+0x120)=1;
        Word(c+0x124)=2;
        Word(c+0x130)=Bits(660);
        Word(c+0x138)=Bits(335);
        Call(0x7f3b30,{0,batch[0]},{c});
        for (U j=0;j<8;++j) {
            Check(Word(Agent(batch[j])+0x44)!=0);
            U slot=SlotAt(batch[j]);
            Check((Byte(slot+0x35)&7)==4 && Word(slot+0x2c)==Bits(1));
            if (seed) {
                Byte(slot+0x35)=1;
                Word(slot+0x1c)=Bits(targets[j][0]);
                Word(slot+0x20)=Bits(targets[j][1]);
                Word(slot+0x2c)=Bits(samples[j].speed*.25f);
            }
        }
    }
    void Release(U p) {
        Call(0x798d70,{0,0,0,0,p});
        Word(p+0x1b0)=0;
        Drop(p);
    }
    void Save(FILE* file,U i) {
        U batch[8]{};
        for (U j=0;j<Count(i);++j) batch[j]=Make(Index(i,j));
        if (Count(i)==8) Group(batch,i==0);
        {
            Writer out(file);
            Roots(P(&out),false);
            for (U j=0;j<Count(i);++j) {
                U ref[]{batch[Entry(i,j)],unit},owner[2]{};
                Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(ref),2,P(owner)});
            }
        }
        for (U j=0;j<Count(i);++j) Release(batch[j]);
    }
    void Observe(U p,U i,bool after) {
        Sample d(i);
        U m=Word(p+0x758),a=Word(p+0x768);
        Check(m && a && Word(m)==p && Word(p+0x1b0)==P(armyData));
        for (U j=0;j<6;++j) Show(Word(m+0x30+4*j));
        Check(Word(m+0x30)==Bits(d.vx) && Word(m+0x34)==Bits(d.vy) && Word(m+0x38)==Bits(d.vz));
        Check(!std::memcmp(&Word(m+0x3c),d.previous,12));
        U n=Word(p+0x858);
        Check(n && Word(n+0x58)==p);
        Show(Word(n+0x60));
        for (U off:{0xc,0x10,0x28,0x2c,0x30,0x34,0x38,0x3c,0x58,0x5c,
                        0x6c,0x88,0x8c,0x90,0x94}) Show(Word(a+off));
        Show(Byte(a+0x54)&1);
        if (!after) {
            Check(Word(a+0x3c)==0 && !Word(a+0x88) && !Word(a+0x8c));
            Check(!Word(a+0x90) && !Word(a+0x94) && !Word(a+0x44));
            Check(Word(n+0x60)==unsigned(d.active));
            Check(Word(a+0xc)==Bits(d.x) && Word(a+0x10)==Bits(d.z));
            Check(Word(a+0x58)==Word(a+0x2c) && Word(a+0x5c)==Word(a+0x30));
        } else if (i<16) {
            Check(Word(a+0x3c)==Bits(d.active ? 1.f : 0.f));
            Check(Word(a+0xc)==Bits(firstStep[i][0]) && Word(a+0x10)==Bits(firstStep[i][1]));
        }
    }
    void Load(FILE* file,U i) {
        U batch[8]{};
        {
            Reader in(file);
            Roots(P(&in),true);
            for (U j=0;j<Count(i);++j) {
                U owner[2]{};
                U info=Call(0xb66610,{},{P(&in),P(owner)});
                Check(Word(info) && Word(info+4)==unit);
                Word(info+16)=2;
                batch[Entry(i,j)]=Word(info);
            }
        }
        for (U j=0;j<Count(i);++j) Observe(batch[j],Index(i,j),false);
        if (Count(i)==8) Group(batch,false);
        // The coasting command reenables speed-through-goal before steering.
        if (i==1) for (U p:batch) Call(0x6611b0,{0,Word(p+0x858)},{1});
        Call(0xb42330,{planner},{Bits(.1f)});
        for (U j=0;j<Count(i);++j) Observe(batch[j],Index(i,j),true);
        std::puts("");
        for (U j=0;j<Count(i);++j) Release(batch[j]);
    }
};
} // namespace motionrestart
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitarchive32::RegisterUnit();
    navwave::Setup();
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    motion32::RegisterEnums();
    for (unsigned f:{0x107da50,0x107a720,0x107a760,0x107a7b0,0x106df00,0x106df40,0x106df60,0x106dfc0,
                     0x106dfe0,0x106e020,0x106e060,0x106e080,0x106e0c0,0x106e400,0xb661b0}) Call(f);
    int rc=entityser::Run<motionrestart::Original>(argc>1?std::atoi(argv[1]):512);
    motion32::FinishMotion();
    unitarchive32::FinishUnit();
    return rc;
}
