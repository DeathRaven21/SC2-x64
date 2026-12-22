#include "attack_path_host.h"
#include "../surface_travel_fixture.h"

namespace travel {
using namespace platoon32;
// The isolated runner does not unwind the game's MSVC C++ exceptions.
// Invoke the DrawDebugCircle catch block with a synthetic frame and check
// the continuation it returns for the normal callback cleanup.
struct Error {
    U* vtable;
    U seen=0;
    static const char* __thiscall What(Error* self) {
        ++self->seen;
        return "circle test";
    }
};
__attribute__((naked)) static U CircleCatch(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl 8(%esp),%ebp\n\tcall *12(%esp)\n\tpopl %ebp\n\tret");
}
static void VerifyCatch() {
    const auto handler=0x144fe54u;
    auto* name=reinterpret_cast<const char*>(Word(handler+4)+8);
    Check(!std::strcmp(name,".?AVruntime_error@std@@"));
    Check(Word(handler+8)==U(-24) && Word(handler+12)==0x8f3104);
    U slots[]{0,P(reinterpret_cast<void*>(Error::What))};
    Error error{slots};
    U frame[8]{P(&error)};
    Check(CircleCatch(P(frame+6),Word(handler+12))==0x8f30d0 && error.seen==1);
}

struct Driver : attackPath::Original {
    Case t;
    U gate=units[4].Obj();
    explicit Driver(Case test) : attackPath::Original({81}),t(test) {
        std::memset(grids.cost,0,sizeof(grids.cost));
        if (t.Block()) grids.cost[102*128+110]=255;
        for (int cell=0;cell<16;++cell)
            for (int k=0;k<10;++k) influence.ScoresAt(cell,1).observed[k]=t.Threat(cell,k);
        auto point=t.Device();
        std::memcpy(reinterpret_cast<void*>(gate+0xb0),&point,12);
        Word(types[4].Obj()+0x24c)=Bits(t.Range());
        if (t.Gate()) empty.Add(36);
        platoon.At(0x12c)=U(t.Initial())<<24;
        blueprint32::Run(vm,t.Script());
        platoon.Attach(vm,"p");
    }
    void Debug() {
        auto v=t.Stop(2);
        float radius=t.Radius();
        U obj[5]{};
        Check(Call(0x504cf0,{0,P(vm.wrapper)},{P(obj),P(&v)})==P(obj));
        Call(0x8f2ec0,{},{platoon.Obj(),P(obj),P(&radius)});
        Call(0x41f710,{0,P(obj)});
        std::printf("[%s] ",blueprint32::Result(vm).c_str());
        Check(!vm.Top());
    }
    void Travel() {
        U parent[0x190/4]{},thread=Word(root+12);
        std::memcpy(parent,reinterpret_cast<const void*>(root),0x40);
        Point path[]{t.Stop(0),t.Stop(1),t.Stop(2)};
        parent[0x8c/4]=P(path);
        parent[0x90/4]=parent[0x94/4]=P(path+t.Size());
        U used=Call(t.Lift()?0x8efbd0:0x8ef9e0,{},{P(parent)})&255;
        Value(used);
        auto top=Word(thread+16);
        Check((top!=root)==bool(used));
        if (used) {
            Check(Word(top+0x28)==P(parent)+0x3c);
            Check(Word(top)==(t.Lift()?0x1387bdcu:0x1387c28u));
            for (U off=0x40;off<(t.Lift()?0x64u:0x4cu);off+=4) Value(Word(top+off));
            Value(platoon.At(0x12c)>>24);Value(platoon.At(0x130)>>16&255);
            if (!t.Lift()) {
                Value(Word(top+0x54));Value(Word(top+0x4c)==gate+4);
                Word(gate+0x18c)|=256;
            }
            Check(Call(0x4087a0,{thread})&255);
        }
        Value(platoon.At(0x12c)>>24);
        Check(!Word(gate+4));
    }
};
} // namespace travel
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    travel::VerifyCatch();
    porder::Prepare();
    spatial32::Prepare();
    int result=travel::Cases<travel::Driver>(argc>1?std::atoi(argv[1]):480);
    porder::Finish();
    return result;
}
