#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/IssueCommand.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Prop.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "admit_fixture.h"
extern "C" {
#include "lua.h"
}

namespace admit {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory categories[nCats];
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override { return categories[Category(name)]; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Transport : IAiTransport {
    U index,allowed;
    bool CanLoadUnit(Unit* unit) override {
        Show(0x200+index);Show(unit->GetId().value);
        return allowed;
    }
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
};
struct Attacker : IAiAttacker {
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};

struct Native {
    const Data& d;
    ScriptState vm;
    Rules rules;
    Sim sim;
    EntityDB entities;
    Army armies[2];
    Transport transports[nUnits];
    Attacker attacker;
    Agent agent;
    std::shared_ptr<NavigationGroup> group;
    std::uint8_t cells[64*64]{};
    PathGrid grid{64,64,{},cells};
    PathGrids grids{{&grid,&grid},{&grid,&grid}};
    STIMap map{64,64};
    std::unique_ptr<RUnitBlueprint> definitions[count];
    Unit actors[nUnits];
    CUnitMotion motions[nUnits]{CUnitMotion(actors[0]),CUnitMotion(actors[1]),CUnitMotion(actors[2])};
    Prop prop;
    ReconBlip blip;
    CUnitCommand seed;
    CUnitCommandQueue queue{actors};

    static void Init() {}
    explicit Native(const Data& x) : d(x) {
        auto* L=sim.mLua=vm.Get();CScriptObject::Register(L);
        Check(!vm.Run(Script(),"@fixture"));Check(!vm.Run(d.Configure(),"@fixture"));
        sim.mMap=&map;sim.mRules=&rules;sim.mEntities=&entities;sim.mPathGrids=&grids;
        if (d.Bit(8)) std::memset(cells,254,sizeof cells);
        for (U i=0;i<2;++i) {
            auto& army=armies[i];army.mConstant.mIndex=i;
            for (U k=0;k<2;++k) {
                if (d.ally>>k&1) army.mVariable.mSets[1].Add(k);
                if (d.enemy>>k&1) army.mVariable.mSets[2].Add(k);
            }
        }
        auto& army=armies[0].mVariable;
        army.mUnknown16C=d.Bit(7);army.mUnknown170=1;
        for (U i=0;i<5;++i) {
            auto* e=i<nUnits?static_cast<Entity*>(actors+i):
                    i==3?static_cast<Entity*>(&prop):static_cast<Entity*>(&blip);
            definitions[i]=std::make_unique<RUnitBlueprint>("actor",&rules);
            auto& bp=*definitions[i];
            bp.mBlueprintOrdinal=32+i;
            for (U j=0;j<nCats;++j) if (d.category[j]>>i&1) rules.categories[j].mSet.Add(32+i);
            if (i<nUnits) {
                auto& unit=actors[i];
                lua_getglobal(L,TableName(i));
                Check(unit.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
                transports[i].index=i;transports[i].allowed=(d.allowed>>i)&1;
                if (d.transports>>i&1) unit.mTransport=transports+i;
                if (d.motions>>i&1) unit.mUnitMotion=motions+i;
                unit.mVariable.mUnknown114=(d.busy>>i)&1;unit.mVariable.mUnknown115=(d.dead>>i)&1;
                unit.mVariable.mLayer=(d.submerged>>i&1)?LAYER_Seabed:LAYER_Land;
                unit.mArmy=armies+(i!=0);
                auto& a=unit.GetAttributes();
                a.mCommandCaps=ERuleBPUnitCommandCaps(d.caps);
                a.mUnknownB4=d.attributes&1;a.mUnknownB5=d.attributes&2;a.mUnknownB6=d.attributes&4;
                bp.mAI.mAttacker.mIgnoreAlliances=d.Bit(0);
                bp.mAir.mCanFly=d.Bit(1);bp.mBuild.mBuildClearsCommandQueue=d.Bit(4);
                bp.mBuild.mBuildSingle=d.Bit(5);bp.mGeneral.mEnvironmental=d.Bit(6);
                for (U k=0;k<3;++k) if (d.buildable[i]>>k&1) bp.mEconomy.mBuildable.mSet.Add(k);
            } else {
                if (i==4 && !d.Bit(9)) blip.mSource.Set(actors+1);
                e->mVariable.mLayer=d.Bit(10)?LAYER_Air:LAYER_Land;
            }
            e->mConstant.mBlueprint=&bp;e->mConstant.mEntity.value=Id(i);e->mSim=&sim;
            e->mVariable.mTransform28.position={d.origin[0],d.origin[1],d.origin[2]};
            Check(entities.Index(*e));
        }
        definitions[5]=std::make_unique<RUnitBlueprint>("next",&rules);
        definitions[6]=std::make_unique<RUnitBlueprint>(d.queued,&rules);
        auto& a=definitions[0]->mGeneral;auto& next=definitions[5]->mGeneral;
        a.mUpgradesTo.mName=d.to;a.mUpgradesFromBase.mName=d.actorBase;
        next.mUpgradesFrom.mName=d.from;next.mUpgradesFromBase.mName=d.base;next.mSeedUnit.mName=d.seed;
        Unit& actor=actors[0];
        actor.mCommandQueue=&queue;queue.ResetDirty();
        if (d.Bit(11)) actor.mAttacker=&attacker;
        auto& data=actor.mUnitVariable;
        data.mMovement=ERuleBPUnitMovementType(d.mode);data.mPathMove=EPathMoveType(d.path);
        data.mUnknown20=(std::uint64_t(d.Bit(2))<<5)|(std::uint64_t(d.Bit(3))<<45);
        auto& attrs=actor.GetAttributes();attrs.mValues[27]=attrs.mValues[28]=d.limit;
        actor.mNavigationAgent=&agent;
        if (d.bonus) {
            group=std::make_shared<NavigationGroup>();group->mUnknown58=d.bonus;
            agent.mGroup=group;
        }
        if (d.attached) actor.mUnit77C.Set(actors+d.attached);
        if (d.tether) {
            actors[1].SetGuardTarget(actors);actors[1].SetEscortTarget(actors);actors[1].mUnknown9B2=false;
        }
        seed.mVariable.mType=EUnitCommandType(d.oldType);seed.mConstant.mBlueprint=definitions[6].get();
        seed.mUnit.Set(actors+1);seed.mVariable.mTarget.mEntity.value=Id(d.target)+(d.repeat?0:1);
        auto* prior=d.repeat?d.pos:d.prior;
        seed.mVariable.mTarget.mPosition={prior[0],prior[1],prior[2]};
        for (U i=0;i<nUnits;++i) if (d.participants>>i&1) seed.mUnits.Insert(actors+i);
        for (U i=0;i<d.queueCount;++i) queue.mCommands.emplace_back(&seed);
    }
    void Run() {
        SUnitCommand order(EUnitCommandType(d.type));
        order.mTarget.mType=ESTITargetType(d.targetType);order.mTarget.mEntity.value=Id(d.target);
        order.mTarget.mPosition={d.pos[0],d.pos[1],d.pos[2]};
        if (d.type==29 && !d.Bit(12)) order.mBlueprint=definitions[5].get();
        CommandUnits selection;
        for (U i=0;i<nUnits;++i) if (d.selection>>i&1) selection.Insert(actors+i);
        Show(UNIT_CanIssueCommand(order,*actors,d.clear,selection));
        Show(U(queue.mCommands.size()));Show(queue.Dirty());Show(actors->mVariable.mUnknown116);
        auto& other=actors[1];
        Show(other.mUnknown9B2);Show(bool(other.GuardTarget()));Show(bool(other.EscortTarget()));
        auto* L=vm.Get();Check(lua_gettop(L)==0);
        lua_getglobal(L,"log");std::printf("%s",lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace admit

int main(int argc,char** argv) {
    using namespace admit;
    Data kill(32);
    Native test(kill);
    Check(!test.vm.Run("function actor:CheckCanBeKilled() error('denied') end","@error"));
    SUnitCommand order(UNITCOMMAND_KillSelf);
    Check(!UNIT_CanIssueCommand(order,*test.actors,true,{}));
    Check(lua_gettop(test.vm.Get())==0);
    order.mType=UNITCOMMAND_Dock;
    Check(!UNIT_CanIssueCommand(order,*test.actors,true,{}));
    return Cases<Native>(argc,argv);
}
