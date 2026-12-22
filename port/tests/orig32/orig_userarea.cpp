#include "script_state.h"
#include "sim_unit_map.h"
#include "../userarea_fixture.h"

namespace userlist {
struct Playable {
    script32::State ui;
    U grid[3]{0,129,129},map[0x1578/4]{P(grid),0,0,0,128,128};
    U terrain[0x218/4]{0x139e654,P(map)},outer[16]{},session[0x600/4]{};
    U actor[3][0x720/4]{},mesh[3][0x240/4]{};
    unitmap32::DB<3> entries;
    static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
    static U& View() { return *reinterpret_cast<U*>(0x18ca63c); }
    Playable() {
        for (U entry:{0x1066560,0x108e0c0}) Call(entry);
        Call(0x500e80,{0x1528294,0,0,0,0,P(ui.wrapper)});
        session[0x34/4]=P(outer);
        outer[0x34/4]=P(terrain);
        session[0x4c0/4]=~0u;
        session[0x60/4]=P(entries.head);
        session[0x64/4]=3;
    }
    ~Playable() { View()=0; }
    void Beat(U) {}
    void Test(U i) {
        Area s{i};
        View()=s.Active() ? P(session) : 0;
        for (U j=0;j<3;++j) {
            U* a=actor[j];
            entries.nodes[j].key=s.Id(j);
            entries.nodes[j].value=P(a);
            a[0]=j==2 ? 0x139f18c : 0x13a094c;
            a[0x1c0/4]=0x13a09e4;
            a[0xc/4]=P(session);
            a[0x2c/4]=s.Model(j)?P(mesh[j]):0;
            a[0x120/4]=s.Mode(j);
            a[0x1a8/4]=s.Id(j);
            Byte(P(a)+0x161)=s.Enabled(j);
            Byte(P(a)+0x1bb)=s.Previous();
            a[0x288/4]=s.Motion(j);
            a[0x698/4]=s.Flags(j);
            Byte(P(mesh[j])+0x9c)=!s.Shown(j);
            Byte(P(mesh[j])+0xcc)=s.Frozen(j);
        }
        char command[160];
        s.Script(command);
        Check(!ui.Run(command) && !ui.Top());
        U visible=0,frozen=0;
        for (U j=0;j<3;++j) {
            visible|=U(!Byte(P(mesh[j])+0x9c))<<j;
            frozen|=U(Byte(P(mesh[j])+0xcc))<<j;
        }
        s.Report(int(map[2]),int(map[3]),int(map[4]),int(map[5]),visible,frozen,Byte(P(actor[2])+0x1bb)!=0);
    }
};
} // namespace userlist
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return userlist::Run<userlist::Playable>(argc,argv);
}
