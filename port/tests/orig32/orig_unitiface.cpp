#include "statvalues.h"
#include "taskcounts.h"
#include "unit_runtime.h"
#include "../unitiface_fixture.h"

namespace unitiface {
using bvser32::Word;
using bvser32::Slot;
struct Navigator {
    U methods[16]{},vt=P(methods),status=0;
    static U __thiscall Status(U* p) { return p[1]; }
    Navigator() { methods[15]=P(reinterpret_cast<void*>(&Status)); }
};
struct Original {
    Navigator nav;
    unit32::Unit sim;
    U base[2]{0x1375984},client[0x6c0/4]{0x13a094c};
    U unit=sim.Obj(),user=P(client)+0x1c0,agent=0;
    stats32::Stats trees[2]{};
    Original() { Word(user)=0x13a09e4; }
    ~Original() { Clear(); }
    void Clear() {
        for (auto& t:trees) if (t.mRoot) {
            Call(0x40b880,{0,0,0,0,P(&t)});
            t={};
        }
    }
    void Setup(U status,bool linked,bool shared) {
        Clear();
        for (auto& t:trees) Check(Call(0x40b650,{0,0,0,0,P(&t)})==P(&t));
        Word(unit+0x768)=linked ? P(&agent):0;
        Word(unit+0x858)=status ? P(&nav.vt):0;
        nav.status=status-1;
        Word(unit+0x2d8)=P(trees);
        Word(user+0x40)=P(trees+(shared ? 0:1));
    }
    void Probe() {
        for (U p:{P(base),unit,user}) {
            U s=p==unit ? unit:0;
            U u=p==user ? P(client):0;
            Check(Call(Slot(p,0),{0,p})==s && Call(Slot(p,1),{0,p})==s);
            Check(Call(Slot(p,2),{0,p})==u && Call(Slot(p,3),{0,p})==u);
            U value=Call(Slot(p,4),{0,p});
            Check(value==(s ? Word(s+0x768):0));
            Show(value!=0);
        }
        Show(Call(Slot(unit,15),{0,unit})&255);
        Show(Call(Slot(user,15),{0,user})&255);
    }
    void Stat(bool useUser,Lookup op,const char* path) {
        U p=useUser ? user:unit;
        auto find=[&] { return Call(Slot(p,22),{0,p},{P(path)}); };
        U item=op==Find ? find():Call(Slot(p,22-op),{0,p},{P(path),P("unused")});
        Check(item==find());
        Show(item ? 1+Word(item+0x90):0);
    }
};
} // namespace unitiface
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    taskcounts32::Prepare();
    stats32::PrepareValues();
    return unitiface::Run<unitiface::Original>(argc,argv);
}
