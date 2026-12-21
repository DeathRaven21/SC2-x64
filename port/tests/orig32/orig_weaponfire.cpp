#include "weapon_script.h"
#include "unit_runtime.h"
#include "engine_stats.h"
#include "../weaponfire_fixture.h"

namespace weaponfire {
using bvser32::Word;
struct Army {
    U methods[22]{},vt=P(methods),data[8]{},p=P(data);
    static U __thiscall Stats(U* self) { return P(self+1); }
    Army() {
        methods[21]=P(reinterpret_cast<void*>(Stats));
        Call(0x811880,{0,0,0,0,p});
        Call(0x811920,{0,0,0,0,p+0x14});
    }
    ~Army() {
        Call(0x811950,{p+0x14});
        Call(0x63da00,{0,data[1]},{1});
    }
};
struct Original : weaponvm::Script {
    unit32::Unit owner;
    U u=owner.Obj(),bp[0x3c0/4]{};
    Army army;
    Original() : Script(setup) {
        Word(w+0x54)=u;Word(w+0x48)=P(bp);
        Word(w+0x5c)=2;Word(u+0x1b0)=P(&army.vt);
        Word(u+0x290+24)=15;
    }
    ~Original() { Call(0x4034a0,{0,u+0x290}); }
    void Shoot(const Sample& s) {
        Call(0x405770,{0,u+0x290},{P(s.name),U(std::strlen(s.name))});
        *reinterpret_cast<unsigned char*>(u+0x2bd)=s.stats;
        Word(u+0x304)=s.blocked;Word(u+0x31c)=s.knockback?1u<<16:0;
        std::memcpy(reinterpret_cast<void*>(u+0xb0),&s.source,12);
        Word(P(bp)+0xdc)=floats::Bits(s.range);
        std::memcpy(reinterpret_cast<void*>(w+0x68),&s.dest,12);
        if (s.notify) Call(0x7df5e0,{w});
        Call(0x7df600,{},{w});
        Print(Word(w+0xa0));
    }
    void Stats(const char* key) {
        auto* item=reinterpret_cast<stats32::Node*>(Call(0x64f9a0,{},{army.p,P(key),0}));
        if (!item) std::putchar('-');
        else { Print(item->mType);Print(U(item->mValue)); }
    }
};
} // namespace weaponfire
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=weaponfire::Cases<weaponfire::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
