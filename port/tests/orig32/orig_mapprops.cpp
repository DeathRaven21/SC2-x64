#include "bdf.h"
#include "console.h"
#include "statvalues.h"
#include "../mapprops_fixture.h"

namespace mapprops {
inline U& Word(U p) { return *reinterpret_cast<U*>(p); }
struct Original {
    File file;
    U vector;
    static void Console() {
        HookJump(0xefdfec,reinterpret_cast<void*>(console32::IgnoreExit));
        Call(0x420030);
        Call(0x108d500);
        auto* c=console32::FindCommand(variable);
        Verify(c && c->value==0x18ca638 && Word(c->value)==0);
        std::printf("%s %s\n",c->name,c->help);
    }
    static void Finish() {
        Call(0x10be1c0);
        Verify(!console32::FindCommand(variable));
        Call(0x4200f0);
    }
    explicit Original(mapbdf::Reader& input):file(input),vector(Call(0xa87430)) {
        std::int64_t ticks=0;
        unsigned bytes=0;
        Verify(file.Load("entry.win.bdf",ticks,bytes)==0 && file.Count()==1);
        Verify(vector && !Word(vector+4));
        Call(0xa874a0,{0,0,vector},{2});
        U first=Word(vector+4);
        Verify(first && Word(vector+8)==first+128 && Word(first+0x1c)==0x3f800000 &&
               Word(first+0x38)==0x3f800000 && (Word(first+0x3c)&255)==1);
    }
    ~Original() { Call(0xa86490,{0,0,0,0,vector}); }
    void Sample(int mode) {
        Word(0x18ca638)=U(mode);
        for (U i=0;i<8;++i) std::putchar(Call(0xa865e0,{},{i})&255);
        U progress=0;
        Verify(Call(0xa86620,{},{vector,P(file.Data(0)),P(&progress)})&255);
        U first=Word(vector+4),end=Word(vector+8),count=(end-first)/64;
        std::fwrite(&count,4,1,stdout);
        for (U p=first;p!=end;p+=64) {
            float scale;
            std::memcpy(&scale,reinterpret_cast<void*>(p+56),4);
            Emit(reinterpret_cast<stats32::Text*>(p)->c_str(),
                 reinterpret_cast<void*>(p+28),scale,Word(p+60)&255);
        }
    }
};
} // namespace mapprops
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    return mapprops::Run<mapprops::Original>(argc,argv);
}
