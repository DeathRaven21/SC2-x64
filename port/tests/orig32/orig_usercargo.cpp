#include "user_list.h"
#include "../usercargo_fixture.h"

namespace userlist {
struct Cargo : Original {
    U side[0x300/4]{},slots[2]{P(side),0};
    U other[0x1c0/4]{0x139f18c};
    unitmap32::DB<4> all;
    U ids[3][8]{},weak[8][2]{};
    Cargo() {
        view.data[0x408/4]=P(slots);
        view.data[0x40c/4]=P(slots+2);
        for (U j=0;j<3;++j) {
            all.nodes[j].key=12+j;
            all.nodes[j].value=units[j].Address();
        }
        all.nodes[3].key=20;
        all.nodes[3].value=P(other);
        view.data[0x60/4]=P(all.head);
        view.data[0x64/4]=4;
    }
    void Test(U i) {
        Loads f{i};
        for (U j=0;j<3;++j) {
            U p=units[j].Address();
            for (U k=0;k<f.Size(j);++k) ids[j][k]=f.Id(j,k);
            Word(p+0xb8)=P(ids[j]);
            Word(p+0xbc)=P(ids[j]+f.Size(j));
            Byte(p+0x15d)=f.Dead(j);
            Byte(p+0x15c)=f.Building(j);
        }
        for (U k=0;k<f.Avatars();++k) {
            U j=f.Entry(k);
            weak[k][0]=j==3 ? 0 : units[j].Address()+8;
        }
        side[0x26c/4]=P(weak);
        side[0x270/4]=P(weak+f.Avatars());
        side[0x274/4]=P(weak+8);
        view.data[0x4c0/4]=f.Focus();
        Word(0x18ca63c)=f.Active() ? view.Address() : 0;
        Submit(cargoScript);
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    userlist::Prepare({0x108df80,0x108dfb0,0x108df90,0x108de90});
    return userlist::Run<userlist::Cargo>(argc,argv);
}
