#include "bvser.h"
#include "../gsmmode_fixture.h"
#include <windows.h>

namespace gsmmode {
using bvser32::Word;
struct Original {
    unsigned char provider[0x360]{};
    explicit Original(U initial) {
        Word(0x18f206c)=0;
        Word(0x18f2070)=initial;
        Word(0x18f207c)=P(provider);
    }
    ~Original() { Word(0x18f207c)=0; }
    void Activate() { Word(0x18f206c)=1; }
    void Set(U mode,bool available) {
        provider[0x359]=available;
        Call(0xaeeb20,{0,0,0,0,mode});
    }
    U Mode() const { return Word(0x18f2070); }
};
} // namespace gsmmode
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    SetImport(0x10c5588,reinterpret_cast<void*>(GetCurrentThreadId));
    return gsmmode::Run<gsmmode::Original>(argc,argv);
}
