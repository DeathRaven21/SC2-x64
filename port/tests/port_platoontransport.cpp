#include "ai_brain_lua.h"
#include "platoon_transport_fixture.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/PlatoonTransport.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace ptransport {
using namespace aibrain64;
struct Rules final : Catalog {
    EntityCategory cargo,gates,exp,empty;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"TRANSPORTATION")) return cargo;
        if (!std::strcmp(name,"TELEPORTATION")) return gates;
        if (!std::strcmp(name,"EXPERIMENTAL")) return exp;
        return empty;
    }
};
struct Native {
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    Rules rules;
    std::unique_ptr<RUnitBlueprint> types[actors];
    Unit units[actors];
    std::unique_ptr<CAiTransportImpl> transports[actors];
    CPlatoon pool,team;
    explicit Native(Case c) {
        sim.mRules=&rules;sim.mTick=c.Tick();sim.mEntities=&db;
        team.mSim=pool.mSim=&sim;
        team.mArmy=pool.mArmy=&army;
        pool.mUniqueName=c.Pool() ? "ArmyPool":"Other";
        army.mPlatoons={&team,&pool};
        for (int i=0;i<actors;++i) {
            types[i]=std::make_unique<RUnitBlueprint>("unit",&rules);
            auto& bp=*types[i];
            bp.mBlueprintOrdinal=c.Ordinal(i);
            bp.mTransport.mStorageSlots=c.Slots(i);bp.mTransport.mStorageSize=c.Size(i);
            bp.mAI.mBeaconRange=c.Range(i);bp.mGeneral.mTeleportCooldown=c.Cooldown(i);
            if (c.Transport(i)) rules.cargo.mSet.Add(c.Ordinal(i));
            if (c.Gate(i)) rules.gates.mSet.Add(c.Ordinal(i));
            if (c.Experimental(i)) rules.exp.mSet.Add(c.Ordinal(i));
            auto& u=units[i];
            u.mSim=&sim;u.mArmy=&army;u.mConstant.mEntity.value=1+i;u.mConstant.mBlueprint=&bp;
            u.mVariable.mUnknown115=c.Dead(i);u.mUnitVariable.mUnknown04[4]=int(c.Last(i));
            auto p=c.Place(i);
            u.mVariable.mTransform28.position={p.x,p.y,p.z};
            if (c.HasTransport(i)) {
                transports[i]=std::make_unique<CAiTransportImpl>(u);
                u.mTransport=transports[i].get();
            }
            if (i<c.Count()) pool.Assign(u,SQUADCLASS_Unassigned);
            else team.Assign(u,SQUADCLASS_Support);
        }
    }
    ~Native() { army.mPlatoons.clear(); }
    int Slots(int count) { return ArmyPoolTransportSlots(army,count); }
    bool Can() { return PlatoonCanUseTransports(team); }
    U Gate(Point p) {
        auto* u=FindPlatoonTeleporter(team,{p.x,p.y,p.z});
        return u?u->GetId().value:0;
    }
};
} // namespace ptransport
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return ptransport::Cases<ptransport::Native>(argc>1?std::atoi(argv[1]):1024);
}
