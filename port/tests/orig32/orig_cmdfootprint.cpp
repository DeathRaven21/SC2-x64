#include "command_map.h"
#include "../cmdfootprint_fixture.h"

namespace cmdfootprint {
struct Original : destination::Original {
    bool Intersect(Rect2i r,Pos p,bool strict) {
        return Call(0x700f80,{P(&r),0,P(&p)},{U(strict)})&255;
    }
    bool Trace(Pos a,Pos b) {
        return Call(0x83cba0,{0,0,0,0,P(&b),P(&a)},{world.Obj(),owner})&255;
    }
    bool PathTo(Vector3 p) { return Call(0x701250,{owner,P(&p)})&255; }
    bool CenterAt(Center c) { return Call(0x83d190,{0,0,owner,0,P(&c)},{world.Obj()})&255; }
    bool Standing(bool attached) {
        *reinterpret_cast<unsigned char*>(owner+0x9af)=attached;
        return Call(0x702850,{0,0,0,0,0,owner})&255;
    }
};
} // namespace cmdfootprint

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    buildcheck::Prepare();
    Call(0x1074bb0);Call(0x1097ec0);Call(0x1072be0);
    bvser32::Word(0x18f95e8)=1;
    return cmdfootprint::Run<cmdfootprint::Original>(argc>1?std::atoi(argv[1]):4096);
}
