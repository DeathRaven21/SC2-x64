#include "freshscript.h"
#include <cstring>
#include "entitysensors_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntitySensorLua.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/UnitLabelLua.h"

namespace entitysensors {
using namespace Moho;
struct Bindings {
    EntityLuaBindings entity;
    EntitySubclassBindings classes;
    EntitySensorBindings sensors;
    UnitLabelBindings labels;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g) : entity(g),classes(g),sensors(g),labels(g),armies(g) {}
};
static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.probe);
    auto& u=*sim.mEntities->Find(EntId{0})->AsUnit();
    auto state=[&] {
        Show(sim.mDirty.mPrev==&u.mDirty);
        for (auto word:u.mVariable.mAttributes.mWords) Show(word);
        auto& intel=*u.mSpatial->intel;
        for (int i=1;i<=8;++i) {
            Show(intel.Radius(EIntel(i)));
            float delay=intel.Delay(EIntel(i));
            U bits;
            std::memcpy(&bits,&delay,sizeof bits);
            Show(bits);
        }
        for (auto& s:u.mUnitVariable.mUnknown78) Name(s.c_str());
    };
    state();
    u.mDirty.Unlink();
    freshscript::Probe(sim.mLua,d.missing);
    Verify(sim.mDirty.mPrev==&u.mDirty);
    freshscript::Probe(sim.mLua,d.finish);
    state();
}
} // namespace entitysensors

int main(int argc,char** argv) {
    return freshscript::Cases<entitysensors::Trial,entitysensors::Bindings>(argc,argv,entitysensors::Play);
}
