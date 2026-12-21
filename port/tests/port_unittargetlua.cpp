#include "unit_methods.h"
#include "unittargetlua_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitTargetLua.h"

namespace unittargetlua {
using namespace unitmethods64;
// The load query represents bone space, independent of storage slots.
struct Carrier : IAiTransport {
    CAiTransportImpl storage;
    Unit* target=nullptr;
    bool canLoad=false;
    bool CanLoad(const RUnitBlueprint* bp) const override {
        Check(bp==target->GetUnitBlueprint());
        return canLoad;
    }
    bool CanStore(const RUnitBlueprint& bp) const override { return storage.CanStore(bp); }
    void AddToStorage(Unit& cargo) override { storage.AddToStorage(cargo); }
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    UnitTargetBindings methods{game.groups,&sim};
    RUnitBlueprint bp{"target",&rules};
    CAiReconDBImpl recon;
    ReconBlip blip;
    Unit actor,cargo;
    Carrier carrier;
    Native() {
        gpg::SER_RunHelpers();
        game.Describe("TransportAddUnitToStorage","moho.entity_methods",true);
        game.Initialize(init);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        Check(cargo.CScriptObject::Attach(Global(game.L,"cargo")));
        Check(blip.CScriptObject::Attach(Global(game.L,"blip")));
        game.army.mConstant.mArmyName="ARMY_1";
        game.army.mRecon=&recon;
        sim.mArmies={&game.army};
        actor.mSim=cargo.mSim=&sim;
        actor.mConstant.mEntity.value=9;
        cargo.mConstant.mEntity.value=7;
        cargo.mConstant.mBlueprint=&bp;
        carrier.target=&cargo;
        carrier.storage.mUnit=&actor;
    }
    ~Native() {
        recon.mBlips.clear();
        game.army.mRecon=nullptr;
        actor.mTransport=nullptr;
    }
    void Play(const Trial& t) {
        recon.mBlips.clear();
        if (t.found) recon.mBlips.emplace(actor.GetId().value,&blip);
        actor.mTransport=t.carrier ? &carrier:nullptr;
        carrier.canLoad=t.canLoad;
        auto& s=carrier.storage;
        s.mTeleporter=t.teleporter;
        s.mUsed=t.used;
        s.mReserved=t.reserved;
        s.mSlots=t.capacity;
        bp.mTransport.mStorageSize=t.size;
        bp.mTransport.mTeleportTime=t.time;
        aibrain64::Run(game.vm,"sample()");
        std::puts(Result(game.vm).c_str());
        std::printf("%d %u %u\n",s.mUsed,unsigned(cargo.mParent.Get()==&actor),
                    unsigned(cargo.mUnit77C.Get()==&actor));
        if (cargo.mParent.Get()) s.RemoveFromStorage(cargo);
        Check(!cargo.mParent.Get() && !cargo.mUnit77C.Get());
    }
};
} // namespace unittargetlua
int main(int argc,char** argv) { return unittargetlua::Run<unittargetlua::Native>(argc,argv); }
