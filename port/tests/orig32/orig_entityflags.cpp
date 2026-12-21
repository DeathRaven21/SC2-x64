#include "unit_runtime.h"
#include "../entityflags_fixture.h"

namespace entityflags {
using namespace bvser32;
struct Original {
    unit32::Entity plain,prop;
    unit32::Unit unit;
    U army[0x120/4]{};
    U e=0;
    void Set(int kind,U index,bool missing,U flags,bool building,U offset,U* bits,U n) {
        Word(prop.Obj())=0x137bf74;
        e=kind==0?plain.Obj():kind==1?unit.Entity():prop.Obj();
        army[2]=index;
        Word(e+0x1a8)=missing?0:P(army);Word(e+0x88)=flags;
        Word(e+0x184)=building;
        auto base=P(army)+8;
        Word(base+0xf8)=offset;Word(base+0x100)=P(bits);Word(base+0x104)=P(bits+n);
    }
    U Index() const { return Call(0x75e740,{e}); }
    bool IsProp() const { return Call(Slot(e,6),{0,e})==prop.Obj(); }
    bool IsBuilding() const { return Call(Slot(e,13),{0,e})&255; }
    bool Flag(U i) const { return Call(Slot(e,32),{0,e},{i})&255; }
    bool Ally(U i) const { return Call(0x65f3f0,{0,i,P(army)+8})&255; }
};
} // namespace entityflags

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityflags::Cases<entityflags::Original>(argc,argv);
}
