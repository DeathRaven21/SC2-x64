#include "bvser.h"
#include "taskcounts.h"
#include "../unitowners_fixture.h"

namespace unitowners {
using namespace bvser32;
struct Original {
    static U Allocate(U n) {
        U p=Call(0xefe00e,{},{n});
        std::memset(reinterpret_cast<void*>(p),0,n);
        return p;
    }
    void Components(Plan d) {
        U counter=0;
        Check(Call(0x7a21c0,{},{P(&counter)})==P(&counter));
        Value(taskcounts32::Count(0x7a3d10));
        U request[2]{P(request),P(request)},platform[2]{P(platform),P(platform)};
        U slot=0;
        if (d.Present(0)) {
            slot=Allocate(0x1e8);
            Check(Call(0x7b21a0,{slot})==slot);
            if (d.Present(1)) {
                U r=Word(slot+0x164)=Allocate(32);
                request[0]=request[1]=r;
                Word(r)=Word(r+4)=P(request);
            }
        }
        Value(request[1]==P(request));
        Call(0x7a2210,{P(&slot)});
        Check(request[0]==P(request) && request[1]==P(request));
        for (U i=0;i<2;++i) {
            slot=0;
            if (d.Present(2+i)) {
                slot=Allocate(0x48);
                Check(Call(0x794c10,{},{slot,0})==slot);
            }
            Call(0x7a2270,{P(&slot)});
        }
        slot=0;
        if (d.Present(4)) {
            slot=Allocate(20);
            Check(Call(0x794d80,{0,0,0,0,slot})==slot);
        }
        Call(0x7a22e0,{P(&slot)});
        slot=0;
        if (d.Present(5)) {
            slot=Allocate(0x80);
            Word(slot)=Word(slot+4)=P(platform);
            platform[0]=platform[1]=slot;
        }
        Value(platform[1]==P(platform));
        Call(0x7a2340,{P(&slot)});
        Check(platform[0]==P(platform) && platform[1]==P(platform));
        slot=d.Present(6)?Allocate(24):0;
        Call(0x7a23d0,{P(&slot)});
        slot=0;
        if (d.Present(7)) {
            slot=Allocate(24);
            Check(Call(0x712180,{},{slot})==slot);
        }
        Call(0x7a2490,{P(&slot)});
        slot=0;
        if (d.Present(8)) {
            slot=Allocate(32);
            Call(0x71c610,{0,0,0,0,slot},{0});
        }
        Call(0x7a2550,{P(&slot)});
        slot=0;
        if (d.Present(9)) {
            slot=Allocate(0x4c);
            Check(Call(0x7af5f0,{},{slot,0})==slot);
        }
        Call(0x7a2620,{P(&slot)});
        slot=d.Present(10)?Allocate(8):0;
        Call(0x7a2690,{P(&slot)});
        Call(0x7a21e0);
        Value(taskcounts32::Count(0x7a3d10));
    }
    struct Probe {
        U vt,id,*slot;
        static void __thiscall Drop(Probe* p,U deleting) {
            Check(deleting==1);
            Value(p->id);
            if (p->id==4) Value(*p->slot!=P(p));
        }
    };
    void VirtualOwners(Plan d) {
        U methods[]{P(reinterpret_cast<void*>(Probe::Drop))},slot=0;
        // Guard formation, animation tree, attacker, dispatchers, navigator,
        // builder, silo and transport all use the first deleting virtual.
        U functions[]{0x7a2420,0x7a24f0,0x7a26c0,0x7a2720,0x7a2720,0x7a2770,
                      0x7a27d0,0x7a2820,0x7a2870,0x7a28d0};
        for (U j=0;j<10;++j) {
            Probe object{P(methods),j+10,&slot};
            slot=d.Present(j+11)?P(&object):0;
            Check(Call(0x7a2750,{P(&slot)})==slot);
            Check(Call(0x7a28b0,{P(&slot)})==(slot?0u:~0u));
            Call(functions[j],{P(&slot)});
        }
        Probe old{P(methods),4,&slot},next{P(methods),5,&slot};
        slot=d.Present(21)?P(&old):0;
        U replacement=d.Present(22)?P(&next):0;
        Call(0x7a2500,{P(&slot),0,replacement});
        Check(slot==replacement);
        Call(0x7a24f0,{P(&slot)});
    }
    void Links(Plan d) {
        U a[2]{P(a),P(a)},b[2]{P(b),P(b)},shell[3][20]{};
        for (auto& item:shell) {
            U node=P(item)+0x48;
            Word(node)=Word(node+4)=node;
            Call(0x7a2970,{P(item),P(a)});
        }
        for (U j=0;j<3;++j)
            if (d.Present(j+24)) Call(0x7a2970,{P(shell[j]),P(b)});
        for (auto head:{P(a),P(b)}) {
            U h=Word(head+4),n=0;
            while (h!=head) {
                Check(++n<=3 && Word(Word(h+4))==h);
                Value((h-P(shell)-0x48)/sizeof(shell[0])+1);
                h=Word(h+4);
            }
            Value(0);
        }
        for (U j=0;j<3;++j) {
            U link=P(shell[j])+0x48;
            Call((d.i+j)&1?0x7a29b0:0x7a76f0,{link});
            Check(Word(link)==link && Word(link+4)==link);
        }
        Check(a[0]==P(a) && b[0]==P(b));
    }
};
} // namespace unitowners
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    taskcounts32::Prepare();
    return unitowners::Run<unitowners::Original>(argc,argv);
}
