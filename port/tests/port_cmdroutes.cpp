#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CommandCostume.h"
#include "../src/moho/CommandAttack.h"
#include "../src/moho/CommandFire.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/CommandMove.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "gpg/Archive.h"
#include "gpg/Log.h"
#include "cmdroutes_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdroutes {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory sets[nCats];
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override { return sets[Category(name)]; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Nav : CAiNavigatorImpl {
    void AbortMove(bool force) override { Show(0x80+force); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
};
struct Parent : CCommandTask {
    using CCommandTask::CCommandTask;
    int Execute() override { return -1; }
};
struct Trace : gpg::LogTarget {
    void OnMessage(int category,const std::string& line,const std::vector<std::string>&,int) override {
        Check(category==1);BuildAssist(line.c_str());
    }
};
struct Native : CommandTaskFactory,IAiTransport,IAiSiloBuild,NavigationGroupPlanner {
    const Data& d;
    Rules rules;
    Army army;
    ScriptState vm;
    Sim sim;
    RUnitBlueprint now{"actor",&rules},next{"next",&rules},third{"other",&rules};
    RAbilityBlueprint ability{"one",&rules};
    Unit actors[3];
    Unit& u=actors[0];
    CUnitMotion motion{u};
    Nav nav;
    Agent agent;
    std::shared_ptr<NavigationGroup> group;
    ReconBlip blip;
    CUnitCommand cmd;
    CUnitCommandQueue queue{&u};
    CTaskStage stage;
    CTaskThread thread{&stage};
    Parent parent{&thread,&u,&sim,nullptr};
    Trace log;
    struct Actions : CommandTaskActions {
        void AdjustDestination(Unit&,gpg::Vector3&,gpg::Rect2f&,bool,bool) override { std::abort(); }
        void SetWeaponTarget(UnitWeapon&,const SCommandTarget&) noexcept override { std::abort(); }
        void FireWeapon(UnitWeapon&) override { std::abort(); }
        void Kill(Unit& actor,Entity* source,const char* reason,float amount) override {
            Check(source==&actor && !std::strcmp(reason,"Damage") && !amount);Show(0x710);
        }
    } actions;

    static void Init() {
        COMMAND_RegisterCostumeTask();UNIT_RegisterBlueprintReflection();gpg::SER_RunHelpers();
    }
    explicit Native(const Data& input):d(input) {
        gpg::GetLogBuffer()->AddTarget(&log);
        sim.mRules=&rules;sim.mCommandTasks=this;sim.mCommandActions=&actions;sim.mGroupPlanner=this;
        for (U i=0;i<nCats;++i) for (U j=0;j<3;++j)
            if (d.mask[i]>>j&1) rules.sets[i].mSet.Add(j);
        RUnitBlueprint* bps[]{&now,&next,&third};
        for (U i=0;i<3;++i) {
            Unit& a=actors[i];a.mSim=&sim;a.mArmy=&army;
            auto& bp=*bps[i];bp.mBlueprintOrdinal=i;
            bp.REntityBlueprint::mFootprint.mSizeX=3;bp.REntityBlueprint::mFootprint.mSizeZ=2;
            a.mConstant.mBlueprint=&bp;a.mConstant.mEntity.value=10+i;
            a.mVariable.mTransform28.position={float(i+4),5,8};
            if (i<d.count) cmd.mUnits.Insert(&a);
        }
        if (d.attached) actors[2].mUnit77C.Set(&u);
        if (d.m%2) actors[1].mUnknown9AF=true;
        if (d.type==28 && d.m%3) {
            u.mParent.Set(actors+1);
            if (d.transport) actors[1].mTransport=this;
        }
        if (d.m%3) actors[1].mUnitVariable.mUnknown20|=1LL<<51;
        if (d.blocked) actors[1].mUnitVariable.mUnknown20|=1LL<<17;
        if (d.m==4) u.mUnitVariable.mUnknown20|=1LL<<46;
        u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.caps?~0u:0);
        u.mSiloBuild=d.silo?this:nullptr;u.mUnitMotion=&motion;
        u.mVariable.mLayer=ELayer(d.Layer());
        motion.mVertical=d.Layer()==4?VerticalMotion::Up:VerticalMotion::Down;
        u.mNavigator=d.nav?&nav:nullptr;u.mTransport=d.transport?this:nullptr;
        if (d.agent && d.type!=24 && d.type!=25) u.mNavigationAgent=&agent;
        if (d.group) {
            group=std::make_shared<NavigationGroup>();agent.mGroup=group;
        }
        cmd.mSim=&sim;cmd.mUnknown120=true;cmd.mUnknown121=d.queued;
        cmd.mVariable.mType=EUnitCommandType(d.type);
        cmd.mConstant.mOrientation={0.25f,-1,3,5};
        cmd.mVariable.mSecondaryTarget.mPosition={d.second[0],d.second[1],d.second[2]};
        cmd.mTarget.mPosition={d.point[0],d.point[1],d.point[2]};
        cmd.mTarget.mType=d.target==2?2:1;
        if (d.target<2) cmd.mTarget.mEntity.Set(actors+d.target);
        if (d.target==3) {
            blip.mSource.Set(actors+1);cmd.mTarget.mEntity.Set(&blip);
        }
        queue.mCommands.emplace_back(&cmd);u.mCommandQueue=&queue;
        if (d.type==9 || d.type==10 || d.type==29) {
            if (d.m!=4) cmd.mConstant.mBlueprint=&next;
            if (d.m!=3) army.mVariable.mCategories[1].mSet.Add(1);
            if (d.m!=2) now.mEconomy.mBuildable.mSet.Add(1);
            if (d.m==5) u.GetAttributes().mCategory.mSet.Add(1);
            now.mGeneral.mUpgradesTo.mName=d.to;next.mGeneral.mSeedUnit.mName=d.seed;
            next.mGeneral.mUpgradesFrom.mName=d.from;
        }
        if (d.type==43 || d.type==45) {
            auto* L=vm.Get();Check(!vm.Run(d.Script(),"@fixture"));lua_getglobal(L,"data");
            cmd.mData=LuaObject(L,-1);lua_settop(L,0);
            ability.mResourceId.mName="one";auto& records=u.mUnitVariable.mAbilities;
            records.resize(1);records[0].mEnabled=d.m!=3;records[0].mBlueprint=&ability;
        }
    }

    void LeaveGroup(NavigationAgent& a) override { Show(0x700);a.mGroup.reset(); }
    int Ammo(int slot) override { Show(0x720+slot);return d.Ammo(); }
    bool Full(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
    bool Build(int slot) override { Show(0x730+slot);return true; }
    bool IsTeleporter() const override { Show(0x740);return d.teleporter; }
    bool IsTerminus() const override { Show(0x741);return d.terminus; }
    bool UseCommandGoal() const override { Show(0x742);return d.byGoal; }
    void Detach(Unit* child) override { Check(child==&u);Show(0x743); }
    UnitSet GetCargo(bool all) override {
        Check(!all);Show(0x744);UnitSet passengers;
        if (d.cargo) passengers.Insert(actors+1);
        return passengers;
    }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3 p) override { Show(0x745);Arg(p);return true; }

    void Arg(bool state) { Show(state); }
    void Arg(Unit* p) { Show(p?p->GetId().value:0); }
    void Arg(Unit& p) { Arg(&p); }
    void Arg(CUnitCommand& c) { Check(&c==&cmd); }
    void Arg(Sim& value) { Check(&value==&sim); }
    void Arg(RUnitBlueprint& b) { Check(&b==&next); }
    void Arg(const LuaObject& object) { Check(&object==&cmd.mData); }
    void Arg(const gpg::Vector3& p) { Point(p.x,p.y,p.z); }
    void Arg(const VTransform& t) { Arg(t.position); }
    void Arg(const Quaternionf& q) {
        U words[4];std::memcpy(words,&q,16);for (U word:words) Show(word);
    }
    void Arg(const SCommandTarget& t) {
        Show(t.mType);auto* e=t.mEntity.Get();Show(e?e->mConstant.mEntity.value:0);Arg(t.mPosition);
    }
    void Arg(const CommandUnits& units) {
        Show(U(units.mMembers.size()));
        for (auto* e:units.mMembers) Show(e->mConstant.mEntity.value);
    }
    void Arg(const NavigationGoal& goal) {
        U words[9];std::memcpy(words,&goal,36);for (U word:words) Show(word);
    }
    template<class... Args> CCommandTask* Route(U address,CCommandTask* base,Args&... args) {
        Show(address);Check(base==&parent || (!base && (address==0x6b2ea0 || address==0x6e0530)));
        (Arg(args),...);
        return &parent;
    }
    template<class... Args> CCommandTask* Route(U address,CCommandTask& base,Args&... args) {
        return Route(address,&base,args...);
    }
    CCommandTask* Jump(CCommandTask& v0,CUnitCommand& v1,gpg::Vector3 v2) override {
        return Route(0x6e6870,v0,v1,v2);
    }
    CCommandTask* AssistMove(CCommandTask& v0,const NavigationGoal& v1) override {
        return Route(0x6bb700,v0,v1);
    }
    CCommandTask* FactoryBuild(CCommandTask& v0,RUnitBlueprint& v1,CUnitCommand* v2,Unit* v3) override {
        Check(v2 && !v3);
        return Route(0x6c5940,v0,v1,*v2,v3);
    }
    CCommandTask* MobileBuild(CCommandTask& v0,RUnitBlueprint& v1,const gpg::Vector3& v2,const Quaternionf& v3,const gpg::Vector3& v4) override {
        return Route(0x6c2d80,v0,v1,v2,v3,v4);
    }
    CCommandTask* Attack(CCommandTask& v0,const SCommandTarget& v1,UnitWeapon* weapon) override {
        Check(!weapon);
        return Route(0x6bc2b0,v0,v1,weapon);
    }
    CCommandTask* FormAttack(CCommandTask& v0,const SCommandTarget& v1) override {
        return Route(0x6bc340,v0,v1);
    }
    CCommandTask* Teleport(CCommandTask& v0,const SCommandTarget& v1,Unit& v2,const VTransform& v3,bool v4) override {
        return Route(0x6f9ff0,v0,v1,v2,v3,v4);
    }
    CCommandTask* Guard(CCommandTask& v0,const SCommandTarget& v1) override {
        return Route(0x6e48f0,v0,v1);
    }
    CCommandTask* Escort(CCommandTask& v0,const SCommandTarget& v1) override {
        return Route(0x6dc4d0,v0,v1);
    }
    CCommandTask* Patrol(CCommandTask& v0,const NavigationGoal& v1,bool v2) override {
        return Route(0x6ee510,v0,v1,v2);
    }
    CCommandTask* Ferry(CCommandTask& v0,const gpg::Vector3& v1) override {
        return Route(0x6dead0,v0,v1);
    }
    CCommandTask* FormPatrol(CCommandTask& v0,const NavigationGoal& v1) override {
        return Route(0x6ee580,v0,v1);
    }
    CCommandTask* Reclaim(CCommandTask& v0,const SCommandTarget& v1) override {
        return Route(0x6f1e50,v0,v1);
    }
    CCommandTask* Capture(CCommandTask& v0,const SCommandTarget& v1) override {
        return Route(0x6cf220,v0,v1);
    }
    CCommandTask* Upgrade(CCommandTask& v0,RUnitBlueprint& v1) override {
        return Route(0x6c35e0,v0,v1);
    }
    CCommandTask* Script(CCommandTask& v0,const LuaObject& v1) override {
        return Route(0x6f7c70,v0,v1);
    }
    CCommandTask* Repair(CCommandTask& v0,Unit& v1) override {
        return Route(0x6c4a00,v0,v1);
    }
    CCommandTask* Sacrifice(CCommandTask& v0,const SCommandTarget& v1) override {
        return Route(0x6f6170,v0,v1);
    }
    CCommandTask* PodAssist(CCommandTask& v0) override {
        return Route(0x6ef820,v0);
    }
    CCommandTask* PodDock(CCommandTask& v0) override {
        return Route(0x6f0870,v0);
    }
    CCommandTask* WaitForFerry(CCommandTask& v0,const NavigationGoal& v1,Unit* v2) override {
        return Route(0x6df1a0,v0,v1,v2);
    }
    CCommandTask* CarrierRetrieve(CCommandTask& v0,const CommandUnits& v1) override {
        return Route(0x6d1180,v0,v1);
    }
    CCommandTask* CarrierLand(CCommandTask& v0,Unit& v1) override {
        return Route(0x6d1b30,v0,v1);
    }
    CCommandTask* Refuel(CCommandTask& v0,Unit& v1) override {
        return Route(0x6f56f0,v0,v1);
    }
    CCommandTask* CallTeleport(CCommandTask& v0,Unit& v1) override {
        return Route(0x6cbb10,v0,v1);
    }
    CCommandTask* CallTransport(CCommandTask& v0,Unit& v1) override {
        return Route(0x6ca5e0,v0,v1);
    }
    CCommandTask* CallLandTransport(CCommandTask& v0,Unit& v1) override {
        return Route(0x6cafd0,v0,v1);
    }
    CCommandTask* CallAirStaging(CCommandTask& v0,Unit& v1) override {
        return Route(0x6cc710,v0,v1);
    }
    CCommandTask* LoadUnits(CCommandTask& v0,const CommandUnits& v1) override {
        return Route(0x6fb660,v0,v1);
    }
    CCommandTask* CarrierLaunch(CCommandTask& v0,const NavigationGoal& v1,const CommandUnits& v2) override {
        return Route(0x6d2500,v0,v1,v2);
    }
    CCommandTask* UnloadUnits(CCommandTask& v0,const NavigationGoal& v1,const CommandUnits& v2,CUnitCommand* v3) override {
        bool linked=v3!=nullptr;
        return Route(0x6fca20,v0,v1,v2,linked);
    }
    CCommandTask* Ability(CCommandTask* v0,Unit& v1,Sim& v2,CUnitCommand& v3) override {
        return Route(0x6b2ea0,v0,v1,v2,v3);
    }
    CCommandTask* GroupSync(CCommandTask* v0,Unit& v1,Sim& v2,const gpg::Vector3& v3) override {
        return Route(0x6e0530,v0,v1,v2,v3);
    }

    void Run() {
        auto* root=d.type==43 || d.type==45?nullptr:&parent;
        if (d.type==12 && d.m==0) {
            auto* task=dynamic_cast<CUnitAttackTargetTask*>(CommandTaskFactory{}.CreateTask(root,u,cmd));
            Check(task && task->mParent==root && !task->mFormation && !task->mWeapon);
            Check(task==thread.mTaskTop && task->mTarget==cmd.mTarget);
            auto* saved=u.mNavigator;
            u.mNavigator=nullptr;
            delete task;
            u.mNavigator=saved;
            Check(thread.mTaskTop==root);
        }
        auto* out=sim.mCommandTasks->CreateTask(root,u,cmd);
        Show(out?out==&parent?1:2:0);
        if (auto* t=dynamic_cast<CUnitMoveTask*>(out)) {
            Show(0x6eb010);Show(Bits(t->mGoal.x));Show(Bits(t->mGoal.y));Show(t->mTransport);
        } else if (auto* t=dynamic_cast<CUnitFormAndMoveTask*>(out)) {
            Show(0x6eb8e0);Show(Bits(t->mGoal.x));Show(Bits(t->mGoal.y));
        } else if (auto* t=dynamic_cast<CUnitFireAtTask*>(out)) {
            Show(0x6d63c0);Arg(t->mTarget);Show(t->mSilo);
        } else if (auto* t=dynamic_cast<CUnitResurrectTask*>(out)) {
            Show(0x6d73f0);Arg(t->mTarget.Get());
        } else if (auto* t=dynamic_cast<CUnitOpenVendorTask*>(out)) {
            Show(0x6d7cc0);Arg(t->mTarget.Get());t->mUnknown24=4;
        } else if (auto* t=dynamic_cast<CUnitCostumeTask*>(out)) {
            Show(0x6da540);Show(t->mLayer);Show(U(t->mSets.size()));Show(t->mRefresh);
        } else Check(!out || out==&parent);
        if (out && out!=&parent) {
            Check(!root || thread.mTaskTop==out);
            u.mNavigator=nullptr;
            delete out;
        }
        Show(u.mUnknown1A1);Show(u.mVariable.mUnknown116);Show(motion.mTargetLayer);
        Show(u.mUnitVariable.mFlags68[3]);Show(U(cmd.mUnits.mMembers.size()));
        queue.mCommands.clear();u.mCommandQueue=nullptr;
    }
};
} // namespace cmdroutes
int main(int argc,char** argv) { return cmdroutes::Cases<cmdroutes::Native>(argc,argv); }
