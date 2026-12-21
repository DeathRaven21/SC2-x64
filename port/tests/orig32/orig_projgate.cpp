#include "weapon_script.h"
#include "blueprint.h"
#include "../projgate_fixture.h"

namespace projgate {
using bvser32::Word;
struct Rules {
    U* vt=methods;
    U methods[51]{},data[8]{},bits[6]{};
    static U __thiscall Lookup(Rules* r,const char* name) {
        U p=P(r->bits+Category(name));
        r->data[4]=p;r->data[5]=p+4;
        return P(r->data);
    }
    Rules() { methods[50]=P(reinterpret_cast<void*>(Lookup)); }
};
struct Original {
    script32::State vm;
    Rules rules;
    U sim[0xb70/4]{},armies[3][0x1b0/4]{},links[3]{},stream[0x9cc/4]{};
    U first[0x3d8/4]{},other[0x3d8/4]{},def[2][0x280/4]{};
    U p=P(first),e=P(other),set=e+0x2d0;
    Original() {
        Word(0x18cebbc)=0x7fc00000;
        Word(P(def[1])+0xb4)=Bits(1);
        blueprint32::Run(vm,setup);
        sim[0x8cc/4]=P(&rules);sim[0x924/4]=P(stream);
        for (U i=0;i<3;++i) {
            auto a=P(armies[i]);
            Word(a+8)=i;Word(a+0x108)=P(links+i);Word(a+0x10c)=P(links+i+1);
        }
        for (U i=0;i<2;++i) {
            U o=i?e:p;
            Call(0x4fb060,{},{o});
            Word(o)=0x13747f4;
            Word(o+0x194)=P(def[i]);Word(P(def[i])+0x5c)=i;
            Word(o+0x190)=0x30000001+i;
            Word(o+0x1a4)=P(sim);
            scripttask32::Attach(vm,o,i?"target":"projectile");
        }
        Word(set)=Word(set+4)=set;
        Word(set+8)=Word(set+12)=Word(set+20)=set+24;
        Word(set+16)=set+40;
        Word(e+0x98)=Bits(1);
        Word(e+0xa8)=Bits(7);Word(e+0xac)=Bits(3);Word(e+0xb0)=Bits(9);
        Word(p+0x3c0)=Bits(1);Word(p+0x3c4)=Bits(2);Word(p+0x3c8)=Bits(4);
    }
    ~Original() {
        Word(p+0x3b8)=0;
        for (auto o:{e,p}) Call(0x4fb400,{},{o});
    }
    void Step(const Case& v) {
        Call(0x411510,{v.seed,0,P(stream)});
        for (U i=0;i<6;++i) rules.bits[i]=((v.mask[0]>>i)&1)+2*((v.mask[1]>>i)&1);
        Word(p+0x1a8)=v.from<3?P(armies[v.from]):0;
        Word(e+0x1a8)=P(armies[v.to]);
        links[v.to]=v.ally ? 1u<<v.from : 0;
        Word(p+0x3a4)=v.friendly;
        Word(p+0x3ac)=U(v.locked)<<16;
        Word(P(def[0])+0x274)=U(v.tracking)<<16;
        Word(P(def[0])+0x278)=v.must;
        Word(p+0x3b4)=v.target==3?1:v.target;
        Word(p+0x3b8)=v.target==1?e+4:0;
        Word(e+0x1d8)=v.kind;
        Word(e+0x2b4)=v.allowed;
        Word(e)=v.kind==3 && v.shield?0x138416c:0x1371a24;
        Word(set+12)=Word(set+8);
        Word(e+0x300)=Bits(v.chance);
        blueprint32::Run(vm,v.script);
        Show(Call(0x78b5e0,{0,0,0,0,0,p})==e);
        U point[3]{};
        Check(Call(0x78b610,{0,p,0,0,P(point)})==P(point));
        for (auto f:point) Show(f);
        for (int i=0;i<2;++i) Show(Call(0x78cfd0,{p,e})&255);
        Show(stream[624]);Show((Word(set+12)-Word(set+8))/4);
        std::printf(" [%s]",blueprint32::Result(vm).c_str());
    }
};
} // namespace projgate
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=projgate::Cases<projgate::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}