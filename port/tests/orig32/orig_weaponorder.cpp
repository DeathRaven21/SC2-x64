#include "weapon_script.h"
#include "commandtask.h"
#include "unit_runtime.h"
#include "height_map.h"
#include "../weaponorder_fixture.h"

namespace weaponorder {
using bvser32::Word;
using floats::Bits;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
struct Original : weaponvm::Script {
    terrain32::Map heights{8,8};
    U map[0x1578/4]{P(&heights)},sim[0xb70/4]{};
    unit32::Unit owner;
    U u=owner.Obj(),bp[0x3c0/4]{},attack[0xb0/4]{0x1367f84};
    command32::Task parent{};
    scripttask32::Stage stage;
    Original() : Script(setup) {
        Call(0x4fb060,{},{u+8});
        Word(u+8)=0x1375a6c;
        scripttask32::Attach(state,u+8,"owner");
        Word(P(sim)+0x8d0)=P(map);
        Call(0xb7f3f0,{P(sim)+0x58});
        Word(u+0x198)=0x80000003;Word(u+0x1ac)=P(sim);
        Word(u+0x848)=P(attack);
        Word(P(attack)+0x40)=u;Word(P(attack)+0x44)=w;
        Word(P(attack)+0x90)=P(&w);Word(P(attack)+0x94)=P(&w+1);
        Word(P(bp)+0x84)=6;
        Byte(P(bp)+0x130)=Byte(P(bp)+0x134)=1;
        Word(w+0x44)=P(sim);Word(w+0x48)=P(bp);Word(w+0x50)=P(attack);
        Word(w+0x54)=u;Word(w+0x7c)=127;Word(w+0x98)=U(-1);
        Word(w+0xc4)=Bits(10);Word(w+0xcc)=Bits(100);
        parent.unit=u;parent.sim=P(sim);
    }
    ~Original() { Call(0x4fb400,{},{u+8}); }
    void Begin(const Order& order) {
        Byte(u+0x9b2)=0;
        Word(u+0x318)=0;Word(u+0x31c)=order.knockback?1<<16:0;
        Byte(w+0x10c)=!order.disabled;
        parent.result=3;
        U target[8]{2,0,0,Bits(order.x),Bits(1),Bits(order.z),U(-1),0};
        U task=Call(0x6d63c0,{},{P(&parent),P(target)});
        Check(Word(task+0x54)==w);
        stage.NewThread(task);
    }
    void Tick(bool busy) {
        Word(u+0x318)=busy?0x2000:0;
        stage.Tick();
    }
    void Trace() {
        Print(U(parent.result));Print(Word(w+0xa0));
        Print(U(Byte(u+0x9b2))+2*U((Word(u+0x318)&0x2000)!=0)+4*Word(w+0x5c));
        Print(Word(w+0x68));Print(Word(w+0x6c));Print(Word(w+0x70));
    }
    void Cancel() { stage.Destroy(); }
    void Digest() {
        U words[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(words)});
        for (U word:words) Print(word);
    }
};
} // namespace weaponorder
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=weaponorder::Cases<weaponorder::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
