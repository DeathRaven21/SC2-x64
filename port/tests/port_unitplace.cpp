#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/RandomStream.h"
#include "unitplace_fixture.h"

namespace placement {
using namespace Moho;
struct Spec final : ISpec {
    int serial=0;
    int NextBlueprintOrdinal() override { return ++serial; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Port {
    Spec spec;
    RUnitBlueprint unit{"test",&spec};
    CMersenneTwister rng;
    Port() {
        unit.mSource=source;
        unit.mDisplay.mMeshBlueprint.Assign(mainMesh);
    }
    void Seed(U seed) { rng.Seed(seed); }
    std::string Sample(const Input& input) {
        unit.mFootprint.mSizeX=input.x;
        unit.mFootprint.mSizeZ=input.z;
        auto& physics=unit.mPhysics;
        physics.mSkirtOffsetX=input.skirt[0];
        physics.mSkirtOffsetZ=input.skirt[1];
        physics.mSkirtSizeX=input.skirt[2];
        physics.mSkirtSizeZ=input.skirt[3];
        SCoordsVec2 center{input.center[0],input.center[1]};
        floats::Print(unit.SkirtBounds(center));
        floats::Print(unit.FootprintBounds(center));
        floats::Print(SOCellPos::FromCenter(center,input.x,input.z));
        auto& choices=unit.mDisplay.mMeshBlueprintVarieties;
        choices.clear();
        for (U i=0;i<input.count;++i) choices.emplace_back(paths[i]);
        auto mesh=unit.ChooseMesh(input.random ? &rng : nullptr);
        floats::Print(rng.mIndex);
        return mesh.mName;
    }
};
} // namespace placement

int main(int argc,char** argv) {
    return placement::Run<placement::Port>(argc>1 ? std::atoi(argv[1]) : 8192);
}
