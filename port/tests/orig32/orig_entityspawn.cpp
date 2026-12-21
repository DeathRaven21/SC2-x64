#include "entity_spawn.h"
#include "../entityspawn_fixture.h"

namespace spawn {
using namespace spawn32;
struct Original : World {
    U bp[0x200/4]{};
    void Run(const Scenario& s,U i) {
        unit32::Entity raw;
        U e=raw.Obj(),id=Allocate(s.prefix);
        if (i&1) { U second=Allocate(s.prefix);Call(0x76cf70,{db},{id});id=second; }
        Word(sim+0x920)=s.tick;
        if (!s.kind) Check(Call(0x75dc80,{0,0,0,0,0,sim},{e,id,s.mask})==e);
        else if (s.kind==1) {
            Check(!vm.Run("item={}"));
            U table[5]{};
            Call(0x46f8c0,{},{vm.Get(),P("item")});
            Call(0x46f450,{0,P(table)},{P(vm.wrapper),U(-1)});
            Check(Call(0x75da30,{0,0,0,0,0,sim},{e,P(table),id})==e);
            Call(0x41f710,{0,P(table)});
            Print(U(vm.Top()));Call(0x426690,{},{vm.Get(),U(vm.Top())});
            Check(!vm.Run("assert(item._c_object~=nil)"));
        } else {
            Check(Call(0x75d460,{},{e,sim,s.mask})==e);
            Check(Word(e+0x190)==0xf0000000 && !Word(e+0x1cc) && Word(e+0x240)==2);
            Check(Word(head)==e+0x60 && !Word(e+0x40) && !Find(id));
            SetText(P(bp)+8,s.id);SetText(P(bp)+0x24,s.description);
            Word(P(bp)+0xa8)=s.shape;
            Word(P(bp)+0xac)=s.test;
            for (int j=0;j<3;++j) {
                Word(P(bp)+0xb0+j*4)=Bits(s.sizes[j]);
                Word(P(bp)+0xd0+j*4)=Bits(s.offset[j]);
            }
            Word(e+0x194)=P(bp);
            Call(0x75dec0,{0,sim},{e,id});
        }
        Check(Word(e+0x1a4)==sim && Find(id)==e && Word(head)==e+0x60);
        Check(Word(e+0x54)==P(space.grid));
        U task=Word(e+0x40);
        Check(task && Word(task+12)==stage && Word(task+16)==e+0x34 && !Word(e+0x48));
        Print(U(taskcounts32::Count(0x763d10)));
        U a=Word(e+0x1a8);
        Print(a==armies[0]?1u:a==armies[1]?2u:a?3u:0u);
        for (U off:{0x190,0x198,0x1a0,0x5c,0x1cc,0x1d0,0x1d8,0x238,0x23c,0x240,0x244,0x2b4,0x14c}) Print(Word(e+off));
        std::printf("[%s]",Text(e+0x288));
        Print(U(Word(e+0x24)==5));
        Print(Word(e+0x4c));Print(Word(e+0x50));
        U col=Word(e+0x1d4);
        Print(U(col!=0));
        if (col) {
            for (U j=0;j<6;++j) Print(Word(e+0x24c+4*j));
            U size=Word(col)==0x134c5ec?18:7;
            for (U j=1;j<=size;++j) Print(Word(col+4*j));
            if (i&1) {
                // The destructor removes links but leaves the area bytes untouched.
                Call(0x75d740,{e+0x4c});
                space.Add(e,s.mask);
                Check(!Word(e+0x4c) && !Word(e+0x50));
            }
            Word(P(bp)+0xa8)=0;
            Call(0x761b90,{e});
            Check(!Word(e+0x1d4) && !Word(e+0x4c) && !Word(e+0x50));
        }
        if ((i&3)==3) Check(Call(0x76b200,{0,e+0x34},{0})==e);
        else if (i&1) Check(Call(0x75d720,{0,e},{0})==e);
        else Call(0x75e140,{0,e});
        Check(!Find(id) && Word(head)==head && !taskcounts32::Count(0x763d10));
        if (s.kind==2) for (U off:{8,0x24}) Call(0x4034a0,{0,P(bp)+off});
        Call(0x408ec0,{0,stage});
        if (i%5==0) Call(0x76ce40,{},{db});
        Check(!vm.Top());
    }
};
} // namespace spawn
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    spawn32::Prepare();
    int rc=spawn::Cases<spawn::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
