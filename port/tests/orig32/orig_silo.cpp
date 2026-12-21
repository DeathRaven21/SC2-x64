#include "script_task.h"
#include "entity_catch.h"
#include "unit_runtime.h"
#include "../silo_fixture.h"

namespace silo {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Attack {
    U* vt;
    U weapons[4][0x110/4]{},bps[4][0x140/4]{};
    static U __thiscall Count(Attack*) { return 4; }
    static U __thiscall Get(Attack* a,U i) { return P(a->weapons[i]); }
    Attack() {
        static U table[8]{};
        table[6]=P(reinterpret_cast<void*>(Count));table[7]=P(reinterpret_cast<void*>(Get));vt=table;
    }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    Attack a;
    U u=unit.Obj(),s;
    explicit Original(U i) {
        Check(!vm.Run(setup));
        if (i%9==0) Check(!vm.Run("current.OnNukeArmed=false"));
        if (i%5==0) Check(!vm.Run("current.OnSiloBuildEnd=nil"));
        Call(0x4fb060,{},{u+8});
        scripttask32::Attach(vm,u+8,"current");
        for (U k=0;k<4;++k) {
            Weapon data(i,k);
            U b=P(a.bps[k]),w=P(a.weapons[k]);
            Byte(b+0x134)=data.nuke;Byte(b+0x135)=data.anti;Byte(b+0x139)=data.ammo;
            Word(b+0x8c)=Bits(data.seconds);Word(b+0x98)=data.initial;Word(b+0x9c)=data.capacity;
            Word(w+0x48)=b;Byte(w+0x10c)=data.enabled;
            Word(w+0x4c)=data.projectile ? b:0;
            Call(0x4fb060,{},{w+0x10});
            scripttask32::Attach(vm,w+0x10,names[k]);
        }
        if (i%13) Word(u+0x848)=P(&a);
        Word(u+0x318)=0xabcddcba;Word(u+0x31c)=0x43210000;
        Word(u+0x330)=Bits(99);
        Byte(u+0x360)=(i&1)==0;
        Word(u+0x3c0)=Bits(3);Word(u+0x3c4)=Bits(4);Word(u+0x3c8)=Bits(7);
        Word(u+0x860)=s=Call(0x68e210,{},{u});
        Check(Word(s)==0x13676f0 && Word(s+4)==u);
        Call(0xecf870,{},{vm.Get(),P("marker")});
    }
    ~Original() {
        Call(0x68dea0,{0,s},{1});
        for (auto& w:a.weapons) Call(0x4fb400,{},{P(w)+0x10});
        Call(0x4fb400,{},{u+8});
    }
    void Cancel() { Call(0x68db40,{0,s}); }
    void Add(int k,int n) { Call(0x68dad0,{0,s},{U(k),U(n)}); }
    void Build(int k) { Show(Call(0x68daf0,{0,s},{U(k)})&255); }
    void Refresh(bool present) {
        Word(u+0x848)=present?P(&a):0;Call(0x68d960,{0,s});
    }
    void Tick(int blocked) {
        Byte(u+0x18c)=blocked==1;Byte(u+0x18d)=blocked==2;
        Byte(u+0x1a9)=blocked==3;Byte(u+0x363)=blocked==4;
        Call(0x68dc00,{0,s});
    }
    void Probe() {
        Show(Word(s+0x38));Show(Word(s+0x3c));Show(Word(u+0x330));
        Show(Word(u+0x318));Show(Word(u+0x31c));
        Show(Byte(u+0x9b2)+2*Byte(u+0x18e)+4*Byte(u+0x360));
        Byte(u+0x9b2)=Byte(u+0x18e)=0;
        for (U k=0;k<3;++k) {
            U w=Call(0x68dbf0,{0,s},{k});
            Show(Word(u+0x3c0+4*k));Show(w ? U((w-P(a.weapons))/sizeof(a.weapons[0])+1):0);
            Show(Call(0x68dab0,{0,s},{k}));Show(Call(0x68dac0,{0,s},{k}));
            Show((Call(0x68da40,{0,s},{k})&255)+2*(Call(0x68da60,{0,s},{k})&255)+4*Call(0x68da90,{0,s},{k}));
        }
        Check(vm.Top()==1);
    }
    void Trace() {
        U L=vm.Get();Call(0x46f8c0,{},{L,P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,2});
    }
};
} // namespace silo

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    entitycatch32::CheckHandler(0x1451c98,0x68ef64,0x68ef2c,-24);
    script32::Runtime runtime;
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (unsigned f:{0xb5ec70,0xb5edb0,0x1066240,0x10662a0,0x10662b0}) Call(f);
    int result=silo::Cases<silo::Original>(argc,argv);
    for (unsigned f:{0x109bca0,0x109bc40,0x109bbb0}) Call(f);
    return result;
}
