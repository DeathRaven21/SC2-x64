#include "freshscript.h"
#include "scripttransport_fixture.h"
#include "../src/moho/ArmySetupLua.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/UnitTransportLua.h"

namespace scripttransport {
using namespace Moho;
struct Bindings {
    UnitTransportBindings units;
    ArmySetupLuaBindings armies;
    explicit Bindings(LuaInitGroups& g):units(g),armies(g) {}
};
struct Recorder : IAiTransport {
    U calls=0,bits=0;
    gpg::DListNode head;
    UnitSet DetachAll(bool dying) override {
        bits|=U(dying)<<calls++;
        Verify(head.Empty());
        UnitSet set;
        set.MoveToTailOf(&head);
        return set;
    }
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
static void Play(Sim& sim,const Trial& d) {
    sim.mArmies[0]->SetStartPosition({d.x,d.z});
    freshscript::Probe(sim.mLua,d.create);
    auto& unit=*sim.mEntities->Find(EntId{0})->AsUnit();
    auto* saved=unit.mTransport;
    Verify(bool(saved)==d.carrier);
    freshscript::Probe(sim.mLua,d.probe);
    Recorder r;
    unit.mTransport=&r;
    freshscript::Probe(sim.mLua,d.probe);
    unit.mTransport=saved;
    Verify(r.head.Empty());
    Show(r.calls);
    Show(r.bits);
}
} // namespace scripttransport

int main(int argc,char** argv) {
    return freshscript::Cases<scripttransport::Trial,scripttransport::Bindings>(argc,argv,scripttransport::Play);
}