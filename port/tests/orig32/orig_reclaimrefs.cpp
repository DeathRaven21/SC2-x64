#include "command_build.h"
#include "sim_economy.h"
#include "../guardser_fixture.h"

namespace reclaimrefs {
using namespace guardser;
using bvser32::Word;

// CreateWreckageProp catches the script error and releases it before
// continuing at the epilogue. Supply only the caught exception slot.
struct Error {
    U* vt;
    U releases=0;
    static void __thiscall Release(Error* e) { ++e->releases; }
};
__attribute__((naked)) static U __cdecl Catch(U,U) {
    __asm__ volatile("pushl %ebp\n\tmovl %esp,%ebp\n\tsubl $24,%esp\n\t"
                     "movl 12(%ebp),%eax\n\tmovl %eax,-24(%ebp)\n\t"
                     "call *8(%ebp)\n\tleave\n\tret");
}
struct Original {
    static void Init() {
        cmdbuild32::Register();
        simecon32::RegisterEconomy();
        for (U f:{0x1073d50,0x1073d70,0xb661b0}) Call(f);
        U type=bvser32::Lookup(0x1549084);
        Check(Word(type+28)==0x6f1da0 && Word(type+20)==0x6f1db0);
        U vt[]{0,P(reinterpret_cast<void*>(Error::Release))};
        Error e{vt};
        Check(Catch(0x6f3895,P(&e))==0x6f38a5 && e.releases==1);
    }
    static void Finish() {
        Call(0x10a9930);Call(0x10a98d0);
        simecon32::FinishEconomy();
        cmdbuild32::Finish();
    }
    U Make(U n) {
        U ref[2]{};
        Call(0x8a5f40,{0,0,0,0,P(ref)});
        Check(ref[0] && ref[1]==bvser32::Lookup(0x15490a8));
        for (U i=0;i<6;++i) Word(ref[0]+8+4*i)=floats::Bits(X(n+i*17));
        return ref[0];
    }
    void Save(FILE* file,U n) {
        U slot=n&1?Make(n):0,owner[2]{};
        bvser32::Writer a(file);
        if (n&4) Call(0x6f4130,{P(&slot),P(owner),0,0,0,P(&a)});
        else Check(Call(0x6f40b0,{P(&slot),P(owner)},{P(&a)})==P(&a));
        Call(0x6f33d0,{P(&slot)});
    }
    void Load(FILE* file,U n) {
        U head[2]{P(head),P(head)},slot=0,owner[2]{};
        if (n&2) {
            slot=Make(n+512);
            Word(slot)=Word(slot+4)=P(head);head[0]=head[1]=slot;
        }
        bvser32::Reader a(file);
        if (n&8) Call(0x6f40e0,{0,0,0,0,P(&slot),P(&a)},{P(owner)});
        else Check(Call(0x6f4060,{P(&a),0,0,0,P(&slot)},{P(owner)})==P(&a));
        Check(head[0]==P(head) && head[1]==P(head));
        Check(bool(slot)==bool(n&1));
        if (slot) {
            Check(Word(slot)==slot && Word(slot+4)==slot);
            for (U i=0;i<6;++i) Check(Word(slot+8+4*i)==floats::Bits(X(n+i*17)));
        }
        Call(0x6f33d0,{P(&slot)});
    }
};
} // namespace reclaimrefs
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return reclaimrefs::Cases<reclaimrefs::Original>(argc,argv,"reclaimrefs32.tmp");
}
