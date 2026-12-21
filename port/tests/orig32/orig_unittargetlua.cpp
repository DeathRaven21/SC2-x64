#include "unit_methods.h"
#include "../unittargetlua_fixture.h"

namespace unittargetlua {
using namespace unitmethods32;
struct Original : Scene {
    static inline Original* active;
    Sim sim;
    unit32::Unit cargo;
    U b[0x940/4]{},threads[16]{},children[4]{};
    U army[0x310/4]{0x137c9bc},slot=P(army);
    U reconMethods[20]{},recon=P(reconMethods),blip[20]{};
    U transport[0x160/4]{},vt[49]{},p=P(transport),c=cargo.Obj();
    bool found=false,canLoad=false;
    static U __thiscall Find(U,U unit) {
        auto& d=*active;
        Check(unit==d.u || unit==d.c);
        return d.found && unit==d.u ? P(d.blip):0;
    }
    static bool __thiscall Load(U self,U blueprint) {
        Check(self==active->p && blueprint==P(active->b));
        return active->canLoad;
    }
    Original() : Scene(init) {
        active=this;
        Attach(cargo,"cargo");
        Get(P(vm.wrapper),blip+8,"blip");
        reconMethods[19]=P(reinterpret_cast<void*>(Find));
        army[0x270/4]=P(&recon);
        army[0x268/4]=P(&sim);
        auto& name=*reinterpret_cast<stats32::Text*>(army+3);
        std::strcpy(name.small,"ARMY_1");name.size=6;name.capacity=15;
        sim.data[0x938/4]=P(&slot);
        sim.data[0x93c/4]=P(&slot)+4;
        sim.data[0x8dc/4]=P(vm.wrapper);
        Call(0xecd720,{},{vm.Get(),P(&sim)});
        Word(0x18ca52c)=P(&sim);
        Word(u+0x1ac)=Word(c+0x1ac)=P(&sim);
        Word(c+0x19c)=P(b);
        Word(c+0x48)=P(threads);
        Word(c+0x198)=7;
        Word(u+0x198)=9;
        Word(u+0x1e8)=Word(u+0x1ec)=P(children);
        Word(u+0x1f0)=P(children+4);
        Check(Call(0x6a3a60,{},{p})==p);
        std::memcpy(vt,reinterpret_cast<void*>(Word(p)),sizeof vt);
        vt[0x2c/4]=P(reinterpret_cast<void*>(Load));
        Word(p)=P(vt);
        Word(p+12)=u;
    }
    ~Original() {
        Word(p)=0x1368974;
        Call(0x6a6cd0,{0,p},{0});
        Call(0x4fb400,{},{cargo.Entity()});
        Release(blip+8);
        Call(0xecd720,{},{vm.Get(),0});
        Word(0x18ca52c)=0;
        active=nullptr;
    }
    void Play(const Trial& t) {
        found=t.found;
        canLoad=t.canLoad;
        Word(u+0x864)=t.carrier ? p:0;
        Word(p+0x18)=U(t.teleporter)<<8;
        Word(p+0x2c)=U(t.used);
        Word(p+0x30)=U(t.reserved);
        Word(p+0x34)=U(t.capacity);
        b[0x7f8/4]=U(t.size);
        b[0x7f4/4]=floats::Bits(t.time);
        Sample();
        std::printf("%d %u %u\n",int(Word(p+0x2c)),unsigned(Word(c+0x1f4)==u+12),
                    unsigned(Word(c+0x77c)==u+4));
        if (Word(c+0x1f4)) Call(0x6a6260,{0,p},{c});
        Check(!Word(c+0x1f4) && !Word(c+0x77c));
    }
};
} // namespace unittargetlua
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    unitmethods32::Prepare();
    unitmethods32::Register({0x107bcd0,0x107bce0,0x107bcf0,0x107bd00});
    return unittargetlua::Run<unittargetlua::Original>(argc,argv);
}
