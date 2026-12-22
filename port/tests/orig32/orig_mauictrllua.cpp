#include "maui_control.h"
#include "../mauictrllua_fixture.h"

namespace mauitest {
using namespace maui32;
static void __cdecl Log(const char*,...) {}
// Supply dynamic reflection for the abstract base. All concrete virtuals
// and the script object, layout and tree members are the original control.
static U __thiscall Class(void*) { return 0x18ea5f8; }
static U __thiscall Ref(void* self,U* out) {
    out[0]=P(self);
    out[1]=Class(self);
    return P(out);
}
struct Original : State {
    U controls[4][0x140/4]{},storage[29]{};
    U* methods=storage+1;
    Original() { Bind(); }
    U At(U i) { return P(controls[i]); }
    void Build() {
        for (U i=0;i<4;++i) {
            char key[]{char('a'+i),0};
            U p=At(i);
            Construct(p,key,i?At(i==3?1:0):0,key);
            if (!i) {
                Root(p);
                std::memcpy(storage,reinterpret_cast<void*>(Word(p)-4),sizeof(storage));
                methods[0]=P(reinterpret_cast<void*>(&Class));
                methods[1]=P(reinterpret_cast<void*>(&Ref));
            }
            Word(p)=P(methods);
        }
    }
    void Trace() {
        U p=At(1);
        std::printf(" %08x/%08x/%08x",Word(p+0x104),Word(p+0x108),Word(p+0x10c));
        for (U i=0;i<4;++i) {
            p=At(i);
            std::printf(" %08x/%08x/%08x",Word(p+0xf0),Word(p+0xf4),Word(p+0xf8));
        }
    }
    void Collect() {
        for (U i:{1u,3u}) {
            Check(Byte(At(i)+0xec));
            Delete(At(i));
        }
    }
    ~Original() {
        Delete(At(2));
        Delete(At(0));
    }
};
} // namespace mauitest

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    maui32::Prepare(true);
    Call(0xb661b0);
    HookJump(0xb7d2b0,reinterpret_cast<void*>(&mauitest::Log));
    int status=mauitest::Cases<mauitest::Original>(argc,argv);
    maui32::Finish();
    return status;
}
