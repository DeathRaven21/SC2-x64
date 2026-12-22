#include "bvser.h"
#include "../scenecustom_fixture.h"

namespace scenecustom {
using bvser32::Word;
using bvser32::Slot;
struct Batch { bool pending=false;unsigned flushed=0; };
static void __stdcall Flush(Batch* batch) { batch->pending=false;++batch->flushed; }
static void __cdecl Invoke(U* item,Batch* batch) {
    Draw(item[20],!batch->pending);
    batch->pending=true;
}

struct Original {
    U elements[3][31]{},scene[17]{},def[27]{};
    U Id(U i) const { return P(elements[i]); }

    void Begin(U n) {
        for (U i=0;i<3;++i) {
            U id=Id(i);
            Check(Call(0xb115c0,{},{id,P(def),P(scene),1,0})==id);
            Check(Word(id)==0x13a4ffc && !elements[i][29]);
            elements[i][20]=3*n+i;
            Call(Slot(id,2),{0,id},{Bits(n*.005f)});
            Call(Slot(id,11),{0,id});
            Call(Slot(id,12),{0,id});
        }
    }
    void End() {
        for (U i=0;i<3;++i) Call(Slot(Id(i),0),{0,Id(i)},{0});
        Check(!Word(0x18c98a8));
    }
    void Print() {
        auto value=Word(0x18c98a8);
        Focus(value==Id(0)?0:value==Id(1)?1:-1,Word(0x1526a1c)&0xff00);
    }
    void Acquire(U i,bool keys) { Call(Slot(Id(i),9),{0,Id(i)},{U(keys)});Print(); }
    void Release(U i) { Call(Slot(Id(i),10),{0,Id(i)});Print(); }
    void Scroll(U axis,float amount) {
        U id=Id(0);
        bool scroll=Call(Slot(id,13),{0,id},{axis})&255;
        float range[6]={1,2,3,4,5,6};
        Check(Call(Slot(id,14),{0,id},{P(range+1),axis})==P(range+1));
        Check(range[0]==1 && range[5]==6);
        for (U slot=15;slot<=17;++slot) Call(Slot(id,slot),{0,id},{axis,Bits(amount)});
        Range(axis,scroll,range+1);
    }
    void Paint(U draw,U visible) {
        Batch batch;
        for (U i=0;i<3;++i) {
            U id=Id(i);
            elements[i][29]=(draw>>i)&1?U(reinterpret_cast<std::uintptr_t>(Invoke)):0;
            if (visible>>i&1) Call(Slot(id,3),{0,id},{P(&batch)});
        }
        Check(batch.flushed==U(__builtin_popcount(draw&visible)));
    }
};
} // namespace scenecustom

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    HookJump(0x43c680,reinterpret_cast<void*>(&scenecustom::Flush));
    return scenecustom::Run<scenecustom::Original>(argc,argv);
}