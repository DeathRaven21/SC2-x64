#include "platoon.h"
#include "../platoontask_fixture.h"
#include "platoon_factories.h"

namespace platoontask {
extern "C" __attribute__((used)) void __cdecl PlatoonIdle(U unit,U base) {
    Check(base==Word(unit+0x880));
    std::printf("I%u ",Word(unit+0x198));
}
static __attribute__((naked)) void Idle() {
    asm volatile("pushl 4(%esp)\n\tpushl %edi\n\tcall _PlatoonIdle\n\taddl $8,%esp\n\tret $4");
}

struct Original {
    World world;
    Brain brain;
    U stage[5]{};
    unit32::Unit units[count];
    Platoon* platoon=nullptr;
    U target[2][2]{};
    U root=0;
    Original() {
        Install(std::make_index_sequence<38>{});
        HookJump(0x91f130,reinterpret_cast<void*>(Idle));
        Call(0x408d00,{P(stage)});
        brain.At(0xf0)=P(stage);
        world.army[0x26c/4]=P(&brain);
    }
    ~Original() {
        brain.At(0xf0)=0;
        Call(0x408d40,{},{P(stage)});
    }
    void Empty() {
        U blank[17]{};
        Check(Call(0x900e10,{0,0,0,0,P(blank)})==P(blank));
        Check(blank[0]==0x13879e0 && blank[16]==38 && !blank[3] && !blank[7] && !blank[8]);
        Call(0x900960,{0,P(blank)},{0});
    }
    void Init(U i) {
        platoon=new Platoon;
        platoon->Init(world,"alpha","attack","wide");
        for (U k=0;k<count;++k) {
            auto unit=units[k].Obj();
            Word(unit+0x198)=Id(k);
            Word(unit+0x880)=(i+k)%3 ? P(&brain):0;
            if (k<=i%count) Call(0x8421d0,{0,0,0,0,0,k%4},{platoon->Obj(),unit});
            Print(Call(0x841720,{platoon->Obj()},{unit})&255);
        }
        U base[16]{};
        Check(Call(0x900340,{0,0,0,0,0,platoon->Obj()},{P(base)})==P(base));
        Check(base[0]==0x13879d4 && base[7]==platoon->Obj() && base[8]==P(&world.sim));
        Call(0x9003d0,{0,P(base)},{0});
        root=current=Call(0xefe00e,{},{0x44});
        Check(Call(0x9008f0,{0,platoon->Obj()},{root})==root);
        platoon->At(0x100)=root;
        Check(Word(root+0x1c)==platoon->Obj() && Word(root+0x20)==P(&world.sim));
        Check(!Word(root+0x24) && !Word(root+0x28) && !Word(root+0x3c));
        auto array=Call(0xefe00e,{},{8*9});
        Word(root+0x30)=array;
        Word(root+0x34)=Word(root+0x38)=array+8*9;
        for (U j=0;j<9;++j) {
            auto address=array+8*j;
            auto& link=target[j%2][1];
            if (LiveLink(i,j)) {
                Word(address)=P(&link);
                Word(address+4)=link;
                link=address;
            } else {
                Word(address)=0;
                Word(address+4)=0;
            }
        }
        Call(0x9005d0,{0,0,0,0,0,root});
        for (U a=array;a<Word(root+0x34);a+=8)
            Print(Word(a)==P(&target[0][1]) ? 1:Word(a)==P(&target[1][1]) ? 2:0);
        for (auto& t:target) {
            for (auto p=t[1];p;p=Word(p+4)) Print((p-array)/8);
            std::printf(".");
        }
        Call(0x9005d0,{0,0,0,0,0,root});
        Print((Word(root+0x34)-array)/8);
    }
    void Select(U type) { Call(0x841700,{type,platoon->Obj()}); }
    void Tick() { Call(0x408ec0,{0,P(stage)}); }
    void Resume() { Call(0x900dd0,{root}); }
    void Dump() {
        auto thread=Word(root+0xc),top=Word(thread+0x10);
        Print(Call(0x841710,{platoon->Obj()}));
        Print(Word(root+0x24));
        Print(Word(thread+0x18)&255);
        Print(Word(thread+0x14));
        Print(taskcounts32::Count(0x901310));
        Print(taskcounts32::Count(0x409980));
        Print(taskcounts32::Count(0x409ab0));
        if (top!=root) {
            Check(Word(top)==0x1387e3c && Word(top+0x28)==root+0x3c);
            Check(Word(top+0x1c)==platoon->Obj() && Word(top+0x20)==P(&world.sim));
            Print(Word(top+0x24));
        }
        std::printf("|");
    }
    void Release() {
        delete platoon;
        for (auto& u:units) Word(u.Obj()+0x888)=0;
        world.army[0x2c4/4]=P(world.list);
        Tick();
        Check(stage[0]==P(stage) && stage[2]==P(stage+2));
        Check(!target[0][1] && !target[1][1]);
        Print(taskcounts32::Count(0x901310));
        Print(taskcounts32::Count(0x409980));
        Print(taskcounts32::Count(0x409ab0));
    }
};
} // namespace platoontask

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    return platoontask::Run<platoontask::Original>(argc,argv);
}
