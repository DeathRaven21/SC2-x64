#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../entitygeometry_fixture.h"

namespace entitygeometry {
using namespace aibrain32;
struct Original {
    script32::State vm;
    unit32::Unit actor;
    unit32::Entity plain;
    U bp[0x900/4]{},prims[2][19]{};
    U pose[0x90/4]{},ani[4]{P(pose)};
    Original() {
        Word(actor.Obj()+0x82c)=P(ani);
        Describe();
        Apply(vm);
        blueprint32::Run(vm,init);
        for (U e:{actor.Entity(),plain.Obj()}) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,e==actor.Entity());
            scripttask32::Attach(vm,e,e==actor.Entity()?"actor":"plain");
            Word(e+0x194)=P(bp);
        }
    }
    ~Original() {
        for (U e:{actor.Entity(),plain.Obj()}) Call(0x4fb400,{},{e});
    }
    void Play(const Case& c) {
        Word(actor.Obj()+0x31c)=c.states;
        bp[0xb4/4]=floats::Bits(c.height);
        std::memcpy(bp+0xdc/4,c.size,2);
        std::memcpy(bp+0xec/4,c.size+2,2);
        for (U i=0;i<2;++i) {
            U e=i ? plain.Obj():actor.Entity();
            Word(e+0x184)=((c.n>>i)&1)<<8|(((c.n>>(i+3))&1)<<24);
            std::memcpy(reinterpret_cast<void*>(e+0x98),c.rotation,16);
            std::memcpy(reinterpret_cast<void*>(e+0xa8),&c.position,12);
            std::memcpy(reinterpret_cast<void*>(e+0x1ac),c.rotation,16);
            std::memcpy(reinterpret_cast<void*>(e+0x1bc),&c.pending,12);
            U& shape=Word(e+0x1d4);
            Vec offset{1,2,3};
            shape=0;
            if ((c.n+i)%3==1) {
                Vec box[]{c.position,{0,0,1},{0,1,0},{-1,0,0},{1,c.height,4}};
                shape=Call(0x531320,{P(box),0,0,0,P(prims[i]),P(&offset)});
            } else if ((c.n+i)%3==2) {
                gpg::Sphere sphere{c.position,c.height};
                shape=Call(0x531110,{0,P(&sphere),P(&offset)},{P(prims[i])});
            }
        }
        blueprint32::Run(vm,"sample("+std::to_string(c.n)+")");
        std::puts(Result(vm).c_str());
    }
};
} // namespace entitygeometry

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    for (unsigned f:{0x5046e0,0x1066630,0x10783e0,0x1070280,
                     0x773c90,0x773ee0,0x7742c0,0x774420,0x774d50,0x775dc0,0x77b450}) Call(f);
    return entitygeometry::Run<entitygeometry::Original>(argc,argv);
}
