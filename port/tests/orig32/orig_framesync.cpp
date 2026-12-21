#include "bvser.h"
#include "../framesync_fixture.h"
#include <cstring>

namespace framesync {
using bvser32::Word;
static U __thiscall Period(U p) { return p+4; }

// Enter after the score and frame fields, before the beat-complete flag
// is cleared. Keep the original locals (including EBP+0x10) on our stack.
static void __attribute__((naked)) PublishBlock() {
    asm("pushl %ebp; subl $0xb0,%esp; leal 0x90(%esp),%ebp; movl $0x87b4ab,%eax; jmp *%eax");
}
static void __attribute__((naked)) Leave() {
    asm("addl $0xb0,%esp; popl %ebp; ret");
}

struct Original {
    U state[0xb70/4]{},sim=P(state);
    U vt[3]{},setting[2]{},vars[1]{P(setting)};
    explicit Original(U period) {
        vt[2]=P(reinterpret_cast<void*>(Period));
        setting[0]=P(vt);
        setting[1]=period;
        Word(sim+0x9fc)=P(vars);
        Word(sim+0xa00)=P(vars+1);
        Call(0xb7f3f0,{sim+0x58});
    }
    void Set(U slot,const Checksum& value) {
        std::memcpy(state+0xb8/4+4*slot,value.data(),16);
    }
    Checksum Read(U slot) {
        Checksum result;
        std::memcpy(result.data(),state+0xb8/4+4*slot,16);
        return result;
    }
    Checksum Pending() {
        Checksum out;
        Call(0xb7fcd0,{0,0,0,0,sim+0x58,P(out.data())});
        return out;
    }
    void Publish(U beat,const void* data,U size) {
        Word(sim+0x918)=beat;
        Call(0xb7f420,{size,0,0,0,sim+0x58},{P(data)});
        Call(P(reinterpret_cast<void*>(PublishBlock)),{0,0,0,sim});
    }
};
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    bvser32::Word(0x18e4d94)=0;
    HookJump(0x87b63d,reinterpret_cast<void*>(framesync::Leave));
    return framesync::Run<framesync::Original>(argc,argv);
}
