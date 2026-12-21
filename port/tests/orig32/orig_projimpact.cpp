#include "weapon_script.h"
#include "unit_runtime.h"
#include "engine_stats.h"
#include "blueprint.h"
#include "../projimpact_fixture.h"

namespace projimpact {
using bvser32::Word;
struct Army {
    U methods[22]{},vt=P(methods),data[8]{},p=P(data);
    static U __thiscall Stats(U* self) { return P(self+1); }
    Army() {
        methods[21]=P(reinterpret_cast<void*>(Stats));
        Call(0x811880,{0,0,0,0,p});
        Call(0x811920,{0,0,0,0,p+0x14});
    }
    ~Army() {
        Call(0x811950,{p+0x14});
        Call(0x63da00,{0,data[1]},{1});
    }
    void Value(const char* name) {
        auto* item=reinterpret_cast<stats32::Node*>(Call(0x64f9a0,{},{p,P(name),0}));
        Show(item?U(item->mValue):0);
    }
};
struct Listener {
    U method=P(reinterpret_cast<void*>(Event)),vt=P(&method),head=0,value=3;
    static void __thiscall Event(U* self,U event) { self[2]=event; }
};
struct Original {
    script32::State vm;
    Army army;
    Listener listener;
    U sim[0x910/4]{},map[0x1540/4]{},projectiles[2][0x3d8/4]{};
    unit32::Unit unit;
    unit32::Entity prop,other,launcher,wanted;
    U p=P(projectiles[0]),l=launcher.Obj();
    U objects[5]{p,unit.Entity(),P(projectiles[1]),prop.Obj(),other.Obj()};
    Original() {
        blueprint32::Run(vm,setup);
        sim[0x8d0/4]=P(map);
        map[0x1538/4]=Bits(3);
        U tables[]{0x13747f4,0x1375a6c,0x13747f4,0x137bf74,0x1371a24};
        for (U i=0;i<5;++i) {
            U e=objects[i];
            Call(0x4fb060,{},{e});
            Word(e)=tables[i];
            scripttask32::Attach(vm,e,names[i]);
        }
        Word(l+0x288+24)=15;
        const char* tag="LongLabelForUnit";
        Call(0x405770,{0,l+0x288},{P(tag),U(std::strlen(tag))});
        Word(l+0x1a8)=P(&army.vt);
        Word(p+0x2c8)=P(&listener.head);
    }
    ~Original() {
        Call(0x4034a0,{0,l+0x288});
        for (auto e:objects) Call(0x4fb400,{},{e});
    }
    void Step(const Sample& s) {
        U e=s.which ? objects[s.which]:0;
        U t=s.relation==0 ? 0:s.relation==1 ? e:wanted.Obj();
        if (e) {
            Word(e+0x190)=(s.flags&1)?0x40000001:3;
            Word(e+0x14c)=s.layer;
            Word(e+0x1ec)=s.relation==2?t+4:0;
            Word(e+4)=p+0x360;
        }
        map[0x1534/4]=(s.flags>>1)&1;
        U point[]{0,Bits(s.y),0};
        Show(Call(0x761fe0,{P(point),P(sim)},{e})&255);
        std::printf(" %s",reinterpret_cast<const char*>(Call(0x7620d0,{s.kind})));
        listener.value=3;
        Word(l+0x2b4)=s.flags&4?256:0;
        Word(p+0x368)=s.flags&8?l+4:0;
        Word(p+0x334)=Bits(.5f); Word(p+0x2ec)=Bits(2);
        Word(p+0x360)=e?e+4:0; Word(p+0x364)=0;
        Word(p+0x38c)=s.kind;
        Word(p+0x3b4)=s.target; Word(p+0x3b8)=t?t+4:0;
        Show(Call(0x700e80,{e,s.kind},{p+0x3b4})&255);
        blueprint32::Run(vm,s.script);
        Call(0x78cc90,{},{p});
        std::printf(" [%s]",blueprint32::Result(vm).c_str());
        Show(listener.value);
        Show(Word(p+0x334));Show(Word(p+0x38c));Show(Word(p+0x360));Show(Word(p+0x2ec));
        army.Value(hitKey);army.Value(missKey);
    }
};
} // namespace projimpact
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=projimpact::Cases<projimpact::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
