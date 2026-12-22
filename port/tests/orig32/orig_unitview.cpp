#include "bvser.h"
#include "sim_unit_map.h"
#include "../unitview_fixture.h"

namespace userlist {
using bvser32::Slot;
using bvser32::Word;
struct UnitView {
    U view[0x80/4]{},a[0x6c0/4]{0x13a094c},b[0x6c0/4]{0x13a094c},c[0x1c0/4]{0x139f18c};
    unitmap32::DB<3> entities;
    U unit=P(a)+0x1c0;
    UnitView() {
        Word(0x18ca63c)=P(view);
        view[0x60/4]=P(entities.head);
        view[0x64/4]=3;
        Word(unit)=0x13a09e4;
        U ids[]{12,13,20},actors[]{P(a),P(b),P(c)};
        for (U j=0;j<3;++j) {
            entities.nodes[j].key=ids[j];
            entities.nodes[j].value=actors[j];
            Word(actors[j]+0x1a8)=ids[j];
        }
    }
    ~UnitView() { Word(0x18ca63c)=0; }
    void Beat(U) {}
    void Test(U i) {
        Preview f{i};
        f.Pose(a+0x70/4);
        reinterpret_cast<unsigned char*>(a)[0x21e]=f.Factory();
        reinterpret_cast<unsigned char*>(a)[0x15c]=f.Building();
        U* s=a+0x2bc/4;
        s[5]=U(std::strlen(f.Text()));
        s[6]=s[5]<16 ? 15 : s[5];
        if (s[5]<16) std::memcpy(s+1,f.Text(),s[5]+1);
        else s[1]=P(f.Text());
        a[0x300/4]=f.Guard();
        U pose=Call(Slot(unit,7),{0,unit});
        Check(pose==P(a)+0x70);
        U label=Call(0xab5260,{0,P(a)});
        Check(label==P(s));
        U entity=Call(0xab5380,{P(a)});
        f.Report(reinterpret_cast<void*>(pose),entity?Word(entity+0x1a8):~0u,
                 float(CallF(Slot(unit,10),{0,unit})),Call(0xab52b0,{0,P(a)})&255,
                 Call(Slot(unit,14),{0,unit})&255,
                 reinterpret_cast<const char*>(s[6]<16 ? label+4 : Word(label+4)));
        U type[26]{0x13a0a58};
        for (U k:{1,2}) if (i&k) {
            U* p=type+(k==1 ? 0x2c : 0x3c)/4;
            U n=k==1 ? 40 : 20;
            p[0]=Call(0xefe00e,{},{n});
            p[1]=p[2]=p[0]+n;
        }
        Check(Call(Slot(P(type),2),{0,P(type)},{0})==P(type) && type[0]==0x131f4a4);
        for (U offset:{0x2c,0x30,0x34,0x3c,0x40,0x44}) Check(!type[offset/4]);
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return userlist::Run<userlist::UnitView>(argc,argv);
}
