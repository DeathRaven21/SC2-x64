#include "maui_edit.h"
#include "entity_catch.h"
#include "../mauieditlua_fixture.h"

namespace mauitest {
using namespace maui32;
// As in mauictrllua, supply dynamic reflection for the abstract parent.
static U __thiscall Class(void*) { return 0x18ea5f8; }
static U __thiscall Ref(void* self,U* out) {
    out[0]=P(self);out[1]=Class(self);
    return P(out);
}
struct Original : State {
    U root[0x140/4]{},storage[29]{},child=0;
    Original() { Bind(); }
    void Build() {
        U p=P(root);
        Construct(p,"root");
        Root(p);
        std::memcpy(storage,reinterpret_cast<void*>(Word(p)-4),sizeof storage);
        storage[1]=P(reinterpret_cast<void*>(Class));
        storage[2]=P(reinterpret_cast<void*>(Ref));
        root[0]=P(storage+1);
    }
    void Trace() {
        child=Call(0x983d70,{0,P(root),P(root)});
        Check(child && Word(child)==0x138e9ec);
        Style(Word(child+0x188),Word(child+0x184),Word(child+0x180),Byte(child+0x150));
    }
    void End() {
        Call(0x983dc0,{0,P(root)});
        Check(Byte(child+0xec));
        Delete(child,true);
        Delete(P(root));
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::PrepareEdit(true);
    Call(0x1065f10);
    Call(0x1086390);
    Call(0x1086150);
    Call(0x1086170);
    for (unsigned f=0x1086190;f<=0x1086380;f+=16) Call(f);
    entitycatch32::CheckHandler(0x145aa40,0x9952ee,0x9952fe,-24,5);
    int r=mauitest::LuaEditCases<mauitest::Original>(argc,argv);
    mauitest::Check(Call(0x995af0)==0x1577e34);
    Call(0x109b920);
    maui32::FinishEdit();
    return r;
}
