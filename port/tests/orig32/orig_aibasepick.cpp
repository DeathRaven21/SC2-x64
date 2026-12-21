#include "ai_brain_lua.h"
#include "statvalues.h"
#include "../aibasepick_fixture.h"

namespace aibasepick {
using namespace aibrain32;
struct Original {
    script32::State vm;
    Sim sim;
    Brain brain;
    U rng[627]{},bp[0xcc/4]{},manager[0xfc/4]{};
    stats32::Text start[Count]{},expansion[Count]{};
    Original() {
        Apply(vm);
        blueprint32::Run(vm,script);
        brain.Attach(vm,"brain");
        brain.At(0xcc)=P(&sim);brain.At(0xd4)=P(manager);
        sim.data[0x924/4]=P(rng);
        manager[0x4c/4]=P(&brain);manager[0x50/4]=P(bp);
        for (U i=0;i<Count;++i) {
            stats32::Init(start[i],names[i]);
            stats32::Init(expansion[i],names[Count-1-i]);
        }
        bp[0x64/4]=P(start);bp[0x74/4]=P(expansion);
    }
    ~Original() {
        brain.At(0xd4)=0;
        for (U i=0;i<Count;++i) {
            Call(0x4034a0,{0,P(start+i)});
            Call(0x4034a0,{0,P(expansion+i)});
        }
    }
    void Prepare(U i,U a,U b) {
        if (i%97==0) Call(0x411510,{i*10061+47,0,P(rng)});
        bp[0x68/4]=P(start+a);bp[0x78/4]=P(expansion+b);
    }
    std::string Lua(U k) {
        blueprint32::Run(vm,"exercise("+std::to_string(k)+")");
        return Result(vm);
    }
    const char* Expansion() {
        auto p=Call(0x963700,{0,0,0,0,0,P(manager)});
        return reinterpret_cast<const char*>(p);
    }
    U Index() { return rng[624]; }
};
} // namespace aibasepick
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    Call(0x106d2d0);
    aibrain32::Describe();
    return aibasepick::Cases<aibasepick::Original>(argc,argv);
}
