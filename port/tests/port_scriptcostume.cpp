#include "freshscript.h"
#include "scriptcostume_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/CostumeBlueprint.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/UnitAnimation.h"
#include "../src/moho/UnitCostumeLua.h"
#include "../src/moho/UnitLifecycle.h"

namespace scriptcostume {
using namespace Moho;
struct Bindings {
    UnitCostumeBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};
static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    for (auto* action:d.actions) {
        freshscript::Probe(sim.mLua,action);
        auto& state=unit.mLifecycle->mAnimation;
        Show(state && state->player.Get());
        auto* m=unit.mCostumes;
        Show(m!=nullptr);
        if (!m) continue;
        Show(m->ActiveLayer());
        Show(U(m->mCategories.size()));
        for (auto& layer:m->mLayers) {
            Show(U(layer.size()));
            for (auto* costume:layer) std::printf("[%s]",costume->mBlueprintId.c_str());
        }
    }
    if (unit.mCostumes) {
        // The standalone x86 simulation cannot unwind a Lua enum failure.
        freshscript::Probe(sim.mLua,R"lua(
local ok,err=pcall(actor.AddCostumeSet,actor,'coat','bad')
assert(not ok and string.find(err,'Invalid enum value bad'))
)lua");
    }
}
} // namespace scriptcostume

int main(int argc,char** argv) {
    return freshscript::Cases<scriptcostume::Trial,scriptcostume::Bindings>(argc,argv,scriptcostume::Play);
}
