#include "ai_brain_lua.h"
#include "influence_map.h"
#include "height_map.h"
#include "../aithreat_fixture.h"

namespace aithreat {
using namespace aibrain32;
struct Original : influence32::Map {
    script32::State vm;
    Brain brain;
    terrain32::Map heights{256,256};
    U terrain[6]{P(&heights),0,35,32,192,143};
    U sim[0xb70/4]{},army[0x320/4]{0x137c9bc},armies[4]{P(army)};
    Original() {
        Prepare(heights);
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        brain.At(0x34)=P(army);
        brain.At(0xcc)=P(sim);
        army[0x268/4]=P(sim);
        army[0x26c/4]=P(&brain);
        army[0x1ec/4]=Bits(125);
        army[0x1f0/4]=Bits(39);
        sim[0x8d0/4]=P(terrain);
        sim[0x938/4]=P(armies);
        sim[0x93c/4]=sim[0x940/4]=P(armies+4);
        Call(0xb7f3f0,{P(sim)+0x58});
        Init(P(sim),P(army));
    }
    ~Original() { Reset(); }
    std::string Script(int i) {
        blueprint32::Run(vm,"sample("+std::to_string(i)+")");
        return Result(vm);
    }
    void Digest() {
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        for (auto v:digest) Show(v);
    }
};
} // namespace aithreat

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    for (auto f:{0x1064720,0x10671e0,0x1066630,0x1067c90,0x107e6d0,0x107e6b0}) Call(f);
    aibrain32::Bind(0x106d3c0,0x106d420);
    aibrain32::Describe();
    return aithreat::Run<aithreat::Original>(argc,argv);
}
