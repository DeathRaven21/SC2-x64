#include "skirm_idle.h"
#include "../engoutpost_fixture.h"

namespace outpost {
using namespace platoon32;
struct Original : skirmidle::Original {
    U old[0xc4/4]{},task=0;
    category32::Category empty{};
    static U __thiscall Lookup(void*,const char* name) {
        Check(!std::strcmp(name,"MASSEXTRACTION"));
        return P(&static_cast<Original*>(current)->empty);
    }
    static U __thiscall Parse(void*,category32::Category* out,const char* name) {
        Check(!std::strcmp(name,"STRUCTURE -FACTORY"));
        out->Init();
        out->helper=P(&current->world.sim.rules);
        return P(out);
    }
    explicit Original(Case t) : skirmidle::Original(t,false) {
        auto& rules=world.sim.rules;
        rules.vt[50]=P(reinterpret_cast<void*>(Lookup));
        rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        empty.Init();empty.helper=P(&rules);
        Assign(P(bp)+8,"uul0002");
        bp[1]=P(&rules);bp[0x5c/4]=44;
        for (auto* b:{base,old}) {
            Check(Call(0x91d580,{},{P(b)})==P(b));
            b[0x34/4]=P(&self);b[0x38/4]=P(&factories);b[0x3c/4]=P(&engineers);
            b[0x9c/4]=0;
        }
        base[0x68/4]=t.Active();
        base[0xb0/4]=t.Needs();
        base[0x9c/4]=t.Limit();
    }
    ~Original() {
        empty.Reset();
        for (auto* b:{base,old}) {
            b[0x38/4]=b[0x3c/4]=0;
            Call(0x91d620,{},{P(b)});
        }
    }
    void Start(Case t) {
        U p=Call(0x80edf0,{0,P(world.army)},{P(""),P("")});
        for (U i=0;i<t.Count();++i) {
            U u=units[i].Obj();
            if (t.Home(i)) {
                Call(0x91de10,{},{P(old),u});
                Word(u+0x884)=P(item);
            }
            Word(u+0x18c)=t.Dead(i)?256:0;
            Word(u+0x1a8)=t.Removed(i)?256:0;
            Call(0x8421d0,{0,0,0,0,0,(i+trial.i)%6},{p,u});
        }
        U root=Word(p+0x100);
        Word(root+0x40)=10;
        Check(!Call(0x9009e0,{0,root}));
        task=Word(Word(root+12)+16);
        Check(Word(task)==0x13854d4 && Word(task+0x28)==root+0x3c);
    }
    void Step() {
        Value(Call(0x8ceda0,{0,task}));
        Value(Word(task+0x24));
        Value(Word(Word(task+0x28)));
        Value(base[0x98/4]);Value(base[0xb0/4]&255);
        for (auto* b:{base,old}) Value(Call(0x91f290,{0,units[0].Obj(),0,0,0,P(b)}));
        for (auto& v:units) {
            U u=v.Obj(),owner=Word(u+0x880);
            Value(owner==P(base)?1:owner==P(old)?2:0);
            Value(Call(0x94dec0,{u,0,0,0,P(&engineers)})&255);
        }
    }
};
} // namespace outpost

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107eb90);Call(0x107ed30);
    return outpost::Run<outpost::Original>(argc,argv);
}
