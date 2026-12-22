#include "bvser.h"
#include "statvalues.h"
#include "../scenepath_fixture.h"

namespace scenepath {
using bvser32::Word;
Case current{};
U queries=0;
template<class T> U Address(T f) { return P(reinterpret_cast<void*>(f)); }
void __cdecl Resource() {}
U __thiscall Width(U,U head) { Check(!head && queries++==0);return current.Width(); }
U __thiscall Height(U,U head) { Check(!head && queries++==1);return current.Height(); }
bool __thiscall Exists(U,const char* name,U info) {
    Check(!info);
    return current.Exists(name);
}
struct Original {
    U screen[8]{},files[6]{},vfs=P(files),manager[23]{};
    Original() {
        screen[6]=Address(Width);screen[7]=Address(Height);
        files[5]=Address(Exists);
        manager[22]=P(&vfs);
        Word(0x18ca488)=P(manager);
        Word(0x1937314)=1;
        Word(0x18f9760)=P(screen);
    }
    std::string WindowSuffix() {
        stats32::Text text{};
        Check(Call(0xb27800,{0,0,0,0,P(&text)})==P(&text));
        return stats32::Take(text);
    }
    std::string Make(Case t,const char* name,const char* suffix) {
        current=t;queries=0;
        Word(0x18ca540)=t.Controller();
        stats32::Text text{};
        Check(Call(0xb27830,{},{P(&text),P(name),P(suffix)})==P(&text));
        Check(queries==2*U(t.Controller()));
        return stats32::Take(text);
    }
    ~Original() { Word(0x18ca488)=Word(0x18f9760)=Word(0x18ca540)=0; }
};
} // namespace scenepath
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xf21edc,reinterpret_cast<void*>(stats32::Format));
    HookJump(0x47b920,reinterpret_cast<void*>(scenepath::Resource));
    return scenepath::Run<scenepath::Original>(argc,argv);
}