#include "unit_runtime.h"
#include "script_task.h"
#include "build_occupancy.h"
#include "../motioninit_fixture.h"

namespace motioninit {
using bvser32::Word;
static U __thiscall Value(U p) { return p+4; }
struct Rules {
    U* vt;
    U f[51]{},category[8]{},bits=0;
    static U __thiscall Lookup(Rules* p,const char* name) {
        Check(!std::strcmp(name,"POD"));Show(123);
        return P(p->category);
    }
    Rules():vt(f) {
        f[50]=P(reinterpret_cast<void*>(Lookup));
        category[4]=P(&bits);category[5]=P(&bits)+4;
    }
};
struct Original {
    script32::State vm;
    occupancy::Spatial terrain;
    Rules rules;
    U sim[0xb70/4]{},s=P(sim),bp[0x940/4]{0x135aef0},physics[5]{},rng[628]{};
    U vt[3]{0,0,P(reinterpret_cast<void*>(Value))},var[2]{P(vt)},values[1]{P(var)};
    Original() {
        Check(!vm.Run(script));
        Word(0x18df5cc)=0x7f800000;
        Word(0x18ca52c)=s;Word(s+0x8cc)=P(&rules);Word(s+0x8d0)=P(terrain.map);
        Word(s+0x924)=P(rng);Word(s+0xab8)=P(physics);
        Word(s+0x9fc)=P(values);Word(s+0xa00)=P(values)+4;Word(0x18df270+12)=0;
        bp[0x5c/4]=9;
    }
    ~Original() { Word(0x18ca52c)=0; }
    void Test(const Trial& t) {
        terrain.Begin(t);
        Call(0x411580,{t.seed,0,P(rng)});
        rules.bits=t.pod?1u<<9:0;
        var[1]=Bits(t.range);
        unit32::Unit unit;
        U u=unit.Obj(),e=unit.Entity(),motion[0x1e8/4]{},m=P(motion);
        Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
        scripttask32::Attach(vm,e,"actor");
        Word(u+0x1ac)=s;Word(u+0x19c)=P(bp);Word(u+0x154)=t.layer;
        Word(u+0x324)=Bits(.25f);Word(u+0x6c4)=Bits(t.offset);
        Word(u+0x9ac)=t.air?1u<<24:0;
        std::memcpy(bp+0xb0/4,t.dimensions,44);
        bp[0x740/4]=Bits(t.fuel);
        if (t.existing) {
            U old=Call(0x75ed30,{0,0,0,0,e});
            Word(old+4)=Bits(9);Word(old+0x20)=Bits(5);Word(old+0x48)=Bits(-3);
        }
        std::memcpy(&Word(u+0xa0),t.pose,28);
        Check(Call(0x7b2470,{},{m,u})==m && Word(m)==u);
        U body=Word(u+0x2ac);Check(body && Word(body)==P(physics));
        Raw(reinterpret_cast<void*>(body+4),23);
        Raw(motion+1,19);Raw(motion+0x54/4,13);
        Show(Word(m+0x90));Show(Word(m+0x98));Show(Word(m+0x9c));
        Raw(motion+0x128/4,15);Raw(motion+0x1d8/4,4);
        Show(Word(u+0x324));Show(rng[624]);
        Call(0x7b2b40,{0,0,0,0,0,m});
        Call(0xbbc8a0,{},{body});Call(0x4fb400,{},{e});
        Check(!vm.Top());Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::printf("%s\n",reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});Check(!vm.Run("result=''"));
    }
};
} // namespace motioninit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0}) Call(f);
    int result=motioninit::Cases<motioninit::Original>(argc,argv);
    scripttask32::Finish();return result;
}
