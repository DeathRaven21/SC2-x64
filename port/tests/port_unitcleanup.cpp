#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/SimBeat.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitLifecycle.h"
#include "unitcleanup_fixture.h"

namespace cleanup {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char*) const override { std::abort(); }
};
struct Fire : IAiAttacker {
    Unit& unit;
    explicit Fire(Unit& u):unit(u) {}
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void OnDestroy() override { Check(!unit.mUnknown9B1);Show(0x200); }
    ~Fire() override { Check(!unit.mAttacker);Show(0x100+Attacker); }
};
struct Carry : IAiTransport {
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
    ~Carry() override { Show(0x100+Transport); }
};
struct Move : IAiNavigator {
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    void AbortMove(bool) override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    ~Move() override { Show(0x100+Navigator); }
};
struct Build : CAiBuilderImpl {
    ~Build() override { Show(0x100+Builder); }
};
struct AmmoBuild : IAiSiloBuild {
    int Ammo(int) override { std::abort(); }
    bool Full(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
    ~AmmoBuild() override { Show(0x100+Silo); }
};
struct Orders : IAiCommandDispatch {
    U id;
    explicit Orders(U i):id(i) {}
    void Wake() override { std::abort(); }
    ~Orders() override { Show(0x100+id); }
};
struct Now : IAiCommandILDispatch {
    Unit& u;
    explicit Now(Unit& actor):u(actor) {}
    void Wake() override { std::abort(); }
    void DetachAll() override { Check(u.mDispatchIL==this);Show(0x201); }
    ~Now() override { Check(!u.mDispatchIL);Show(0x100+Immediate); }
};
struct Host : SimBeatServices {
    void BindRules(Sim&) override { std::abort(); }
    void UpdatePaths(int) override { std::abort(); }
    void UpdateRecon(IAiReconDB&,unsigned) override { std::abort(); }
    void AfterRecon() override { std::abort(); }
    void DestroyEntity(Entity&) override { std::abort(); }
    void AfterEntities() override { std::abort(); }
    void UpdateDecals(Sim&) override { std::abort(); }
    void UpdateChecksum(Sim&) override { std::abort(); }
};
struct Native {
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    NavigationManager nav;
    Host host;
    Sim sim;
    CUnitCommand cmd[3];
    Unit unit{&sim};
    Native(U mask,bool remove) {
        auto& owned=unit.EnsureLifecycle();
        unit.mConstant.mBlueprint=&bp;bp.mNavigation.mDisableOnKilled=remove;
        sim.mGroupPlanner=&nav;sim.mBeatServices=&host;
        unit.mUnknown9B1=true;
        if (mask>>Attacker&1) unit.mAttacker=(owned.mAttacker=std::make_unique<Fire>(unit)).get();
        if (mask>>Transport&1) unit.mTransport=(owned.mTransport=std::make_unique<Carry>()).get();
        if (mask>>Navigator&1) unit.mNavigator=(owned.mNavigator=std::make_unique<Move>()).get();
        if (mask>>Builder&1) unit.mBuilder=(owned.mBuilder=std::make_unique<Build>()).get();
        if (mask>>Silo&1) unit.mSiloBuild=(owned.mSiloBuild=std::make_unique<AmmoBuild>()).get();
        if (mask>>Dispatch&1) unit.mDispatch=(owned.mDispatch=std::make_unique<Orders>(Dispatch)).get();
        if (mask>>Alternate&1) unit.mAlternateDispatch=(owned.mAlternateDispatch=std::make_unique<Orders>(Alternate)).get();
        if (mask>>Immediate&1) unit.mDispatchIL=(owned.mDispatchIL=std::make_unique<Now>(unit)).get();
        if (mask>>Queue&1) unit.mCommandQueue=(owned.mCommandQueue=std::make_unique<CUnitCommandQueue>(&unit)).get();
        if (mask>>Extra&1) unit.mAlternateQueue=(owned.mAlternateQueue=std::make_unique<CUnitCommandQueue>(&unit)).get();
        if (mask>>Instant&1) unit.mCommandIL=(owned.mCommandIL=std::make_unique<CUnitCommandIL>(&unit)).get();
        for (U i=0;i<3;++i) if (mask>>(Queue+i)&1) {
            cmd[i].mUnits.Insert(&unit);
            if (i==2) unit.mCommandIL->Append(cmd+i);
            else (i?unit.mAlternateQueue:unit.mCommandQueue)->mCommands.emplace_back(cmd+i);
        }
        if (mask>>Agent&1) unit.mNavigationAgent=&nav.CreateAgent({3,7},{0,1});
    }
    void Trace() {
        const void* parts[]={unit.mAttacker,unit.mTransport,unit.mNavigator,unit.mBuilder,unit.mSiloBuild,
            unit.mDispatch,unit.mAlternateDispatch,unit.mDispatchIL,unit.mCommandQueue,unit.mAlternateQueue,
            unit.mCommandIL,unit.mNavigationAgent};
        U mask=0;
        for (U i=0;i<FieldCount;++i) if (parts[i]) mask|=1u<<i;
        Show(mask);Show(unit.mUnknown9B1);Show(!nav.AgentOrder().empty());
        for (auto& c:cmd) { Show(bool(c.mWeakHead));Show(c.mUnits.mMembers.size()); }
    }
    void Stop() { unit.ReleaseCommandHandlers(); }
    void Cleanup() { sim.mBeatServices->CleanupUnit(unit); }
};
} // namespace cleanup
int main(int argc,char** argv) { return cleanup::Cases<cleanup::Native>(argc,argv); }
