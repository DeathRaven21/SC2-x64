#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../unitlinks_fixture.h"

namespace unitlinks {
using namespace aibrain32;
struct Original {
    script32::State vm;
    unit32::Unit actor,peer[count];
    U u=actor.Obj(),members[count]{},queue[11]{},commands[4]{},command[0x178/4]{};
    U vt[49]{},transport[8]{P(vt)},guards[count]{};
    Original() {
        Describe();
        Apply(vm);
        U table[5]{};
        Call(0x500cb0,{0,0,0,0,P(vm.wrapper)},{0x1577d24,P(table)});
        blueprint32::Set(vm.Get(),table,"unit_methods");
        blueprint32::Release(table);
        blueprint32::Run(vm,init);
        for (U i=0;i<=count;++i) {
            U e=i<count ? peer[i].Entity():actor.Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            auto name=i<count ? "peer"+std::to_string(i):std::string("actor");
            scripttask32::Attach(vm,e,name.c_str());
        }
        vt[0xbc/4]=0x6a6b50;
        vt[0xc0/4]=0x6a6c00;
        transport[3]=u;
        Word(u+0x7b8)=P(guards);
        Word(u+0x7f8)=P(members);
        queue[4]=P(commands);
        commands[2]=P(command)+4;
    }
    ~Original() {
        for (auto& p:peer) Call(0x4fb400,{},{p.Entity()});
        Call(0x4fb400,{},{actor.Entity()});
    }
    U Link(U index) { return index<count ? peer[index].Obj()+4:0; }
    void Play(const Trial& t) {
        for (U i=0;i<t.size;++i) members[i]=peer[(i+t.first)%count].Entity();
        Word(u+0x7fc)=P(members+t.size);
        for (U i=0;i<count-t.size;++i) guards[i]=peer[(i+t.first+t.size)%count].Entity();
        Word(u+0x7bc)=P(guards+count-t.size);
        Word(u+0x79c)=Link(t.ferry);
        Word(u+0x7dc)=Link(t.escort);
        Word(u+0x75c)=t.mode ? P(queue):0;
        queue[5]=P(commands+(t.mode<2?0:4));
        commands[0]=t.mode==2 ? 0:P(command)+4;
        command[0x160/4]=t.mode<4 ? 0:Link(t.ferry);
        Word(u+0x90)=t.flags;
        Word(u+0x864)=t.transport ? P(transport):0;
        transport[4]=Link(t.linked);
        if (t.linked<count) {
            U target=peer[t.linked].Obj();
            Word(target+0x18c)=U(t.dead)<<8;
            Word(target+0x1a8)=U(t.destroyed)<<8;
            std::memcpy(reinterpret_cast<void*>(target+0xb0),t.point,12);
        }
        blueprint32::Run(vm,"sample()");
        std::printf("%08x %s\n",Word(u+0x90),Result(vm).c_str());
    }
};
} // namespace unitlinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    for (unsigned f:{0x1097ec0,0x10783e0,0x1070280,0x107ba10,0x107ba20,0x107ba30,0x107ba40,0x107ba50,0x107ba60,0x107ba70}) Call(f);
    return unitlinks::Run<unitlinks::Original>(argc,argv);
}
