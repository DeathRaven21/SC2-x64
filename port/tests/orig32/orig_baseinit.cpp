#include "child_probe.h"
#include "skirm_setup.h"
#include "unit_runtime.h"
#include "../baseinit_fixture.h"

namespace baseinit {
using namespace aibrain32;
struct Original : bases32::World {
    unit32::Unit troop;
    U m,active=0;
    U table[42]{},econ[33]{};
    U bp[6][0x160/4]{},vt[3][8]{},catalog[3][3]{};
    rulecatalog::Tree ids[3];
    static Original& Self() { return *static_cast<Original*>(current); }
    static U __thiscall Economy(void*) { return P(Self().econ); }
    static U __thiscall AsItem(void* self) { return P(self); }
    static U __thiscall Null(void*) { return 0; }
    template<U K> static U __thiscall Catalog(void*) { return P(Self().catalog[K]); }
    template<U K> static U __thiscall Find(void*,const stats32::Text* id) {
        return baseinit::Lookup(K,id->c_str()) ? P(Self().bp[K]):0;
    }
    U Job(U k) { return Word(active+(k==0 ? 0x3c:k==1 ? 0x38:0x40)); }
    stats32::Text& Field(U j,U offset) { return *reinterpret_cast<stats32::Text*>(P(bp[j])+offset); }
    void Prepare(U i) {
        Call(0xecd720,{},{vm.Get(),P(&sim)});
        std::memcpy(table,reinterpret_cast<void*>(army[0]),sizeof table);
        table[9]=P(reinterpret_cast<void*>(Economy));
        army[0]=P(table);
        Call(0x8a2f60,{P(econ)});
        econ[14]=Bits(float(i+50));econ[15]=Bits(float(i+9));
        for (U j=0;j<6;++j) {
            U role=j%3;
            bp[j][0]=P(vt[role]);
            bp[j][0x60/4]=100+j;
            bp[j][0x74/4]=100;
            stats32::Init(Field(j,8),Name(j).c_str());
            stats32::Init(Field(j,0x78),"");
            if (Include(i,j)) ids[role].Add(keys[j/3],bp[j]);
        }
        for (U k=0;k<3;++k) {
            ids[k].Finish(P(catalog[k]));
            for (U j=0;j<3;++j) vt[k][5+j]=P(reinterpret_cast<void*>(k==j?AsItem:Null));
        }
        sim.rules.vt[0x64/4]=P(reinterpret_cast<void*>(Catalog<0>));
        sim.rules.vt[0x68/4]=P(reinterpret_cast<void*>(Catalog<1>));
        sim.rules.vt[0x6c/4]=P(reinterpret_cast<void*>(Catalog<2>));
        sim.rules.vt[0x74/4]=P(reinterpret_cast<void*>(Find<0>));
        sim.rules.vt[0x78/4]=P(reinterpret_cast<void*>(Find<1>));
        sim.rules.vt[0x7c/4]=P(reinterpret_cast<void*>(Find<2>));
    }
    static U __thiscall LookupBase(void*,const stats32::Text*) { return 0; }
    explicit Original(U i) {
        Prepare(i);
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        Call(0x4fb060,{},{troop.Entity()});
        unit32::SetupEntity(troop.Entity(),true);
        scripttask32::Attach(vm,troop.Entity(),"troop");
        *reinterpret_cast<unsigned char*>(troop.Entity()+0x185)=1;
        sim.rules.vt[0x94/4]=P(reinterpret_cast<void*>(LookupBase));
        blueprint32::Run(vm,"configure("+std::to_string(i)+")");
        script32::ChildProbe(P(vm.wrapper),"childPosition()");
        script32::ChildProbe(P(vm.wrapper),"childItems()");
        active=Base("INITIAL");
        m=Word(active+0x44);
        for (U k=0;k<3;++k) {
            U job=Job(k);
            for (U p=Word(job+0x20);p<Word(job+0x24);p+=4)
                std::printf("[%u/%s]",k,Text(Word(p)+8));
        }
    }
    ~Original() {
        for (U k=0;k<3;++k) {
            U job=Job(k);
            for (U p=Word(job+0x20);p<Word(job+0x24);p+=4) {
                Call(0x948290,{0,0,0,0,Word(p)});
                Call(0xbbc8a0,{},{Word(p)});
            }
            Word(job+0x24)=Word(job+0x20);
        }
        for (U j=0;j<6;++j) for (U offset:{8,0x78}) stats32::Take(Field(j,offset));
        Call(0x8a31b0,{0,P(econ)});
        army[0]=0x137c9bc;
        Call(0x4fb400,{},{troop.Entity()});
    }
    void Share(float x,U r) { Call(0x953eb0,{m},{Bits(x),r}); }
    void Fill(U r) { Call(0x954a70,{m},{r}); }
    void Show(U r) {
        for (U j=0;j<9;++j) Value(CallSSE(0x9548a0,{0,0,0,0,0,m},{j,r}));
    }
};
} // namespace baseinit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bases32::Register();
    unit32::RegisterUnits(false);
    for (std::uint32_t fn:{0x1083ea0,0x10845a0,0x106d330,0x1083f00,0x1083f20,0x1083f30,0x1083f40,0x1083f50,0x1083f60,0x1083f70,0x1083f80,0x1083f90}) Call(fn);
    aibrain32::Describe();
    return baseinit::Cases<baseinit::Original>(argc,argv);
}
