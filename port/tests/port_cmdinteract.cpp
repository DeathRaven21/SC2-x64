#include "../src/moho/AiNavigator.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandInteract.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/VendorBlueprint.h"
#include "cmdinteract_fixture.h"

namespace cmdinteract {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    void AbortMove(bool force) override { Show(0x810+force); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Parent : CCommandTask {
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskActions {
    Sim sim;
    Spec spec;
    Army army;
    RUnitBlueprint bp{"owner",&spec},bp2{"target",&spec};
    RVendorBlueprint catalog{"store",&spec};
    Unit unit{&sim},other{&sim};
    CUnitMotion motion{unit};
    UnitVendor store{&other,&catalog},self{&unit,&catalog};
    Agent agent;
    Navigator nav;
    Parent parent;
    std::unique_ptr<CCommandTask> task;
    STIMap map{32,32};
    gpg::BitArray2D clear{32,32},reserved{32,32};
    BuildOccupancy grid{map,clear,clear,nullptr,&reserved};
    U reply;
    static void Init() {
        CUnitResurrectTask r;
        CUnitOpenVendorTask v;
        Check(r.Execute()==kTaskDone && v.Execute()==kTaskDone);
    }
    static void Finish() {}
    void AdjustDestination(Unit& u,gpg::Vector3& p,gpg::Rect2f& r,bool armyFlag,bool reserve) override {
        Check(&u==&unit && reserve && !r.x0 && !r.y0 && !r.x1 && !r.y1);
        Change(p.x,p.y,p.z,armyFlag);
    }
    void SetWeaponTarget(UnitWeapon&,const SCommandTarget&) noexcept override { std::abort(); }
    void FireWeapon(UnitWeapon&) override { std::abort(); }
    void MoveTo(CCommandTask& p,const NavigationGoal& goal,CUnitCommand* command,bool flag) override {
        Check(&p==task.get() && !command && !flag);
        int words[9];std::memcpy(words,&goal,sizeof words);Goal(words);
    }
    void Kill(Unit& u,Entity* src,const char* name,float amount) override {
        Check(!src || src==&unit);
        Event(0x500+(&u==&other)*2+bool(src),name,amount);
    }
    void Resurrect(Unit& u,Entity* src,const char* name,float amount) override {
        Check(&u==&other && src==&unit);
        Event(0x505,name,amount);
    }
    void Verify(UnitVendor& vendor,CommandUnits& users,U code) {
        Check(users.mMembers.size()==1 && users.mMembers[0]==&unit);
        Show(code+(&vendor==&self));
    }
    bool ShowVendor(UnitVendor& vendor,CommandUnits& users) override {
        Verify(vendor,users,0x710);
        return reply&1;
    }
    bool VendCostumes(UnitVendor& vendor,CommandUnits& users,const std::vector<std::string>& items) override {
        Verify(vendor,users,0x720);
        Check(&items==&catalog.mCostumeItems);
        return reply&2;
    }
    bool VendWeapons(UnitVendor& vendor,CommandUnits& users,const std::vector<std::string>& items) override {
        Verify(vendor,users,0x730);
        Check(&items==&catalog.mWeaponItems);
        return reply&4;
    }
    explicit Native(const Data& d) : reply(d.reply) {
        sim.mCommandActions=this;
        sim.mMap=&map;
        sim.mOccupancy=&grid;
        map.SetPlayableArea({8,8,24,24});
        army.mVariable.mUnknown10C=d.army;
        bp.mFootprint={};
        bp.mAltFootprint={};
        std::memcpy(&bp.mFootprint,&d.fp,4);
        bp.mAltFootprint=bp.mFootprint;
        bp.mAltFootprint.mSizeX=2;bp.mAltFootprint.mSizeZ=3;
        bp2.mFootprint={3,2,1,0,0,0,0};
        unit.mConstant.mBlueprint=&bp;
        unit.mVariable.mUnknown117=d.alternate;
        unit.mVariable.mTransform28.position={16,2,16};
        std::memcpy(&unit.mVariable.mTransform28.rotation,d.rotation,16);
        unit.mUnitMotion=&motion;
        unit.mNavigationAgent=&agent;
        unit.mNavigator=d.nav?&nav:nullptr;
        unit.mArmy=&army;
        unit.mVendor=&self;
        other.mConstant.mBlueprint=&bp2;
        other.mVariable.mUnknown115=d.dead;
        other.mVariable.mTransform28.position={d.x,-1,d.z};
        if (d.eligible) other.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Resurrectable;
        bp2.mVendor.mAutoVend=d.autoVend;
        bp2.mVendor.mKillWhenUsed=d.kill;
        bp2.mVendor.mOpenRange=d.range;
        bp2.mPhysics.mSkirtOffsetX=d.physics[0];
        bp2.mPhysics.mSkirtOffsetZ=d.physics[1];
        bp2.mPhysics.mSkirtSizeX=d.physics[2];
        bp2.mPhysics.mSkirtSizeZ=d.physics[3];
        other.mVendor=&store;
        parent.mUnit=&unit;parent.mSim=&sim;
    }
    void Direct() {
        Check(!KillSelfCommand(parent));
        CommandUnits users;
        Check(!store.AutoVend(users));
        users.Insert(&unit);
        Show(store.Use(users));
    }
    void Create(bool vendor,int mode) {
        auto* target=mode==0?nullptr:mode==1?&unit:&other;
        if (vendor) task.reset(CreateOpenVendorTask(parent,target));
        else task.reset(CreateResurrectTask(parent,target));
        Check(task->mResultOut==&parent.mResult && !parent.mResult);
        if (target) Check(target->IUnit::mWeakHead!=nullptr);
        ReserveCommandArea(unit,{4,4,6,6},true);
    }
    void Grid() {
        auto r=unit.mReservedArea;
        Show(r.x0);Show(r.y0);Show(r.x1);Show(r.y1);Show(unit.mUnknown9B3);
        U hash=0;
        for (int i=0;i<32;++i) hash=hash*37+reserved.mBits[i];
        Show(hash);
    }
    void Step(int state) {
        task->mUnknown24=state;
        Show(task->Execute());Show(task->mUnknown24);
        Show(Bits(agent.mHeading));Show(Bits(agent.mFacingX));Show(Bits(agent.mFacingZ));Grid();
    }
    void Destroy(int state) {
        ReserveCommandArea(unit,{10,10,16,16},true);
        task->mUnknown24=state;
        task.reset();
        Check(!unit.IUnit::mWeakHead && !other.IUnit::mWeakHead);
        Show(parent.mResult);Grid();
    }
};
} // namespace cmdinteract
int main(int argc,char** argv) {
    return cmdinteract::Cases<cmdinteract::Native>(argc,argv);
}
