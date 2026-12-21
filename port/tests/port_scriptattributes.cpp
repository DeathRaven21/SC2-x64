#include "freshscript.h"
#include "scriptattributes_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/UnitAttributeLua.h"

namespace scriptattributes {
using namespace Moho;

struct Bindings {
    UnitAttributeBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};

static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    auto* transport=dynamic_cast<CAiTransportImpl*>(unit.mTransport);
    Verify(bool(transport)==d.carrier);
    unit.GetAttributes().mValues[28]=float(d.order)*.25f;
    Show(FloatBits(unit.GetAttributes().mValues[28]));
    unit.mUnitVariable.mFlags68[6]=d.order%7==1;
    if (transport) {
        transport->mUsed=2;
        transport->mReserved=1;
    }
    auto& attrs=unit.GetAttributes();
    for (const auto* code:{&d.probe,&d.finish}) {
        unit.mVariable.mUnknown116=false;
        freshscript::Probe(sim.mLua,*code);
        for (unsigned i:{15,20,25,27,28}) Show(FloatBits(attrs.mValues[i]));
        Show(unit.mVariable.mUnknown116);
        Show(U(attrs.mUnknownA4));
        Show(FloatBits(attrs.mValues[1]));Show(FloatBits(unit.mUnitVariable.mUnknown2C[3]));
        Show(unit.mUnitVariable.mUnknown18);
        if (transport) {
            Show(U(transport->StorageSlots()));
            Show(U(transport->FreeSlots()));
        }
    }
    if (transport) transport->mUsed=transport->mReserved=0;
}
} // namespace scriptattributes

int main(int argc,char** argv) {
    return freshscript::Cases<scriptattributes::Trial,scriptattributes::Bindings>(argc,argv,scriptattributes::Play);
}
