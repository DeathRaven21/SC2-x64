#include "ai_brain_lua.h"
#include "entity_set.h"
#include "../aiattack_fixture.h"

namespace aiattack {
using namespace aibrain32;
using Category=category32::Category;
struct Original {
    script32::State vm;
    Sim sim;
    Brain brains[3];
    U army[3][0x308/4]{};
    U relations[3]{};
    U terrain[3]{},map=P(terrain);
    Blueprint bp[4]{};
    unit32::Unit units[count];
    entityset32::Set sets[3][4];
    Category mobile{},structure{};
    U blips[count][0x2d8/4]{},ordered[count]{};
    U recon[8]{0x136722c,0,0,0,0,P(ordered),P(ordered+count),P(ordered+count)};
    std::string queries;
    inline static Original* current=nullptr;
    static U __thiscall At(void*,U n) {
        return n>=32 && n<36 ? P(current->bp+(n-32)):0;
    }
    static U __thiscall Lookup(void*,const char* name) {
        current->queries+=name[0];
        if (!std::strcmp(name,"MOBILE")) return P(&current->mobile);
        Check(!std::strcmp(name,"STRUCTURE"));
        return P(&current->structure);
    }
    static void Containers() {
        // Force both spare-capacity insertion branches in the original
        // PointVector and packed grid row containers.
        U data=Call(0xefe00e,{},{24*16});
        U points[]{0,data,data,data+24*16},erased=0;
        for (U j=0;j<5;++j) {
            float value[]{float(j),1,2,3,4,5};
            U n=j==1?3:2;
            U at=j==0?0:j==1?1:j==2?0:2;
            Call(0x635220,{0,n},{P(points),points[1]+24*at,P(value)});
        }
        Call(0x633000,{0,0,0,0,P(&erased)},{P(points),points[1]+24,points[1]+72});
        Check(erased==points[1]+24);
        for (U p=points[1];p<points[2];p+=24) std::printf("%x,",Word(p));
        std::puts("");
        Call(0x631150,{0,0,0,0,P(points)});

        data=Call(0xefe00e,{},{20*12});
        U grid[]{0,data,data,data+20*12};
        for (U j=0;j<7;++j) {
            U bits=513+j;
            U row[]{11,0,P(&bits),P(&bits)+4,P(&bits)+4};
            U at=j%2 ? 0:j;
            Call(0x636560,{},{P(grid),grid[1]+20*at,P(row)});
        }
        for (U p=grid[1];p<grid[2];p+=20) {
            Check(Word(p)==11);
            std::printf("%x,",Word(Word(p+8))&2047u);
        }
        std::puts("");
        Call(0x63abc0,{0,0,0,0,grid[1]});
        Check(!Word(grid[1]) && !Word(grid[1]+8));
        Call(0x636540,{0,grid[2]},{grid[1]+20});
        Call(0xbbc8a0,{},{grid[1]});
    }
    Original() {
        current=this;
        Apply(vm);
        blueprint32::Run(vm,init);
        sim.data[0x8d0/4]=P(&map);
        sim.rules.vt[7]=P(reinterpret_cast<void*>(At));
        sim.rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        for (U k=0;k<3;++k) {
            brains[k].Attach(vm,k==0?"brain":k==1?"other":"third");
            brains[k].At(0x34)=P(army[k]);
            brains[k].At(0xcc)=P(&sim);
            army[k][0]=0x137c9bc;
            army[k][2]=indices[k];
            army[k][0x268/4]=P(&sim);
            army[k][0x26c/4]=P(brains+k);
            army[k][0x270/4]=P(recon);
            army[k][0x2f4/4]=P(sets[k]);
            army[k][0x2f8/4]=army[k][0x2fc/4]=P(sets[k]+4);
            army[k][0x300/4]=32;
            army[k][0x304/4]=35;
            U* set=army[0]+0xe0/4+k*8;
            set[2]=P(relations+k);
            set[3]=P(relations+k+1);
        }
        relations[2]=(1u<<indices[1])|(1u<<indices[2]);
        for (U j=0;j<4;++j) bp[j].ordinal=int(32+j);
        for (U j=0;j<count;++j) {
            auto k=ArmyOf(j);
            auto& set=sets[k][j%4];
            Word(set.end)=units[j].Entity();
            set.end+=4;
            auto p=units[j].Obj();
            Word(p+0x198)=Id(j);
            Word(p+0x19c)=P(bp+j%4);
            Word(p+0x1b0)=P(army[k]);
            ordered[j]=P(blips[count-j-1]);
        }
        mobile.Init();
        mobile.helper=P(&sim.rules);
        mobile.Add(35);
        structure.Init();
        structure.helper=P(&sim.rules);
        for (U j:{32,33,35}) structure.Add(j);
        Call(0x63d940,{P(&structure),P(brains)});
        Check(brains[0].At(0x98)==P(&sim.rules));
        PutCategory(vm,sim.rules,"all",{32,33,34,35});
        PutCategory(vm,sim.rules,"even",{32,34});
        PutCategory(vm,sim.rules,"empty",{});
    }
    ~Original() {
        mobile.Reset();
        structure.Reset();
        current=nullptr;
    }
    void Step(U i) {
        terrain[1]=widths[i%8]+1;
        terrain[2]=heights[i%8]+1;
        brains[0].At(0x38)=Enemy(i) ? P(army[Enemy(i)]):0;
        relations[0]=i%7==3 ? 1u<<8:0;
        relations[1]=i%7==1 ? 1u<<5:0;
        queries.clear();
        for (U j=0;j<count;++j) {
            U u=units[j].Obj(),f=Flags(i,j);
            Word(u+0x18c)=(f&1)<<8;
            Word(u+0x1a8)=(f&2)<<7;
            auto pos=Position(i,j);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&pos,sizeof pos);
            blips[j][0x2cc/4]=(f&4) ? 0:u+4;
        }
        Point center{};
        Check(Call(0x62c160,{0,0,0,0,P(&center)},{P(brains)})==P(&center));
        floats::Print(center);
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        U copy[4]{},first=0,last=0;
        Check(Call(0x63d920,{P(brains),0,0,0,P(copy)})==P(copy));
        Call(0x631180,{P(&first),P(copy)});
        Call(0x631190,{P(&last),P(copy)});
        Check(first==copy[1] && last==copy[2]);
        std::printf("%u %u %s %s\n",i,(last-first)/24,queries.c_str(),Result(vm).c_str());
        if (i&2) {
            Call(0x631220,{0,0,0,0,P(copy)});
            Check(copy[1]==copy[2]);
        }
        Call(i&1 ? 0x633090:0x631150,{0,0,0,0,P(copy)});
        Check(!copy[1] && !copy[2] && !copy[3]);
    }
};
} // namespace aiattack

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    Call(0x1067a50);
    Call(0x106d4b0);
    aibrain32::Bind(0x106d1f0,0x106d220);
    aibrain32::Describe();
    return aiattack::Run<aiattack::Original>(argc,argv);
}
