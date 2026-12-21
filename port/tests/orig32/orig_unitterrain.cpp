#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "sim_unit_map.h"
#include "../unitterrain_fixture.h"

namespace unitterrain {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
extern "C" void __cdecl OnPlane(U i) { Number(0x700+(i&255)); }
static __attribute__((naked)) void SwitchLayer() {
    asm volatile("pushl %eax\n\tcall _OnPlane\n\taddl $4,%esp\n\tret $4");
}
struct Original {
    script32::State vm;
    U sim[0xa00/4]{},map[0x1450/4]{},defs[4][5]{},heights[3]{0,17,17},agent[64]{},planner=1;
    unsigned char cells[16*16]{};
    unit32::Unit unit;
    U u=unit.Obj(),bp[0x110/4]{},vt[8]{},attacker[2]{P(vt),0};
    struct Weapon {
        U obj[0x110/4]{},bp[0x1e0/4]{};
        unitmap32::DB<1> match;
    } weapon[3];
    static inline Original* self=nullptr;
    static U __thiscall Count(U obj) { return Word(obj+4); }
    static U __thiscall At(U,U i) { return P(self->weapon[i].obj); }
    Original() {
        self=this;
        aibrain32::Apply(vm);
        blueprint32::Run(vm,std::string(init)+script);
        Call(0x4fb060,{},{unit.Entity()});unit32::SetupEntity(unit.Entity(),true);
        scripttask32::Attach(vm,unit.Entity(),"actor");
        for (U j=0;j<4;++j) {
            blueprint32::Run(vm,"t=TerrainTypes["+std::to_string(j+1)+"]");
            blueprint32::Get(P(vm.wrapper),defs[j],"t");
        }
        for (U z=0;z<16;++z) for (U x=0;x<16;++x) cells[z*16+x]=(x+3*z)%4;
        map[0]=P(heights);map[0x18/4]=P(defs);
        map[0x1428/4]=P(cells);map[0x142c/4]=map[0x1430/4]=16;
        sim[0x8dc/4]=P(vm.wrapper);sim[0x8d0/4]=P(map);sim[0x930/4]=P(&planner);
        bp[0xdc/4]=0xf0302;bp[0xec/4]=0xf0104;
        Word(u+0x19c)=P(bp);Word(u+0x1ac)=P(sim);
        vt[6]=P(reinterpret_cast<void*>(Count));vt[7]=P(reinterpret_cast<void*>(At));
        for (auto& w:weapon) {
            w.obj[0x48/4]=P(w.bp);w.obj[0x54/4]=u;
            w.bp[0x1d4/4]=P(w.match.head);w.bp[0x1d8/4]=1;
        }
    }
    ~Original() {
        for (auto& d:defs) blueprint32::Release(d);
        Call(0x4fb400,{},{unit.Entity()});
    }
    void Apply(const Changes& v) {
        blueprint32::Run(vm,"result=''");
        Word(u+0x154)=v.old;Byte(u+0x18f)=v.alt;
        Byte(u+0x9a8)=v.terrain;Byte(u+0x9b2)=0;
        Word(u+0x768)=v.agent?P(agent):0;
        attacker[1]=v.count;Word(u+0x848)=v.count?P(attacker):0;
        for (U j=0;j<3;++j) {
            auto& w=weapon[j];w.obj[0x7c/4]=0xfff;
            w.match.nodes[0].key=v.mask&(1u<<j)?v.layer:127;
            w.match.nodes[0].value=(v.mask>>(j*5))&31;
        }
        for (int j=0;j<2;++j) Call(0x79ed80,{0,unit.Entity()},{v.layer});
        Call(0x7989a0,{0,0,0,0,0,u});
        for (auto p:{v.from,v.from,v.to}) {
            Call(0x79c720,{0,0,P(&p)},{u});Number(Byte(u+0x9a8));
        }
        Number(Word(u+0x154));Number(Byte(u+0x9b2));
        for (auto& w:weapon) Number(w.obj[0x7c/4]);
        std::printf("%s",blueprint32::Result(vm).c_str());
        Check(!vm.Top());
    }
};
} // namespace unitterrain
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xb41a00,reinterpret_cast<void*>(unitterrain::SwitchLayer));
    return unitterrain::Run<unitterrain::Original>(argc,argv);
}
