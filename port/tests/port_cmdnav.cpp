#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandNavigation.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTask.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "cmdnav_fixture.h"

namespace cmdnav {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        LookupEvent(name);
        return category;
    }
};
struct Agent : CAiNavigatorImpl {
    void AbortMove(bool flag) override { Trace(0x80+flag); }
    void SetSpeedThroughGoal(bool flag) override { Trace(0x90+flag); }
};
struct Attacker : IAiAttacker {
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetDesiredTarget(const SCommandTarget& t) override {
        Require(!t.mType && !t.mEntity.Get() && !t.mPosition.x && !t.mPosition.y && !t.mPosition.z);
        Require(t.mBone==-1 && !t.mMobile);
        Trace(0x60);
    }
};
struct Parent : CCommandTask {
    int Execute() override { std::abort(); }
};
struct Native : AiSkirmishBase {
    Rules rules;
    Sim sim;
    RUnitBlueprint bp{"orders",&rules};
    Unit unit{&sim},other{&sim};
    Agent nav;
    Attacker attack;
    CUnitCommand cmd[2];
    CUnitCommandQueue queue{&unit};
    HeightMap heights{8,8};
    STIMap map{heights};
    static void Init() {}
    static bool Capability(U caps,int type) { return HasCommandCapability(caps,EUnitCommandType(type)); }
    void UnitIdle(Unit& u) override {
        Require(&u==&unit && u.mSkirmishBase==this);
        Trace(0xaa);
    }
    explicit Native(const Data& d) {
        Samples(heights.Data());
        map.SetWater(d.water,d.level);
        sim.mMap=&map;
        sim.mRules=&rules;
        for (U i=32;i<128;++i) if (d.mask&(1u<<(i%32))) rules.category.mSet.Add(i);
        bp.mBlueprintOrdinal=d.ordinal;
        bp.mAir.mCanFly=d.fly;
        unit.mUnitVariable.mUnknown20=d.flags;
        unit.mVariable.mUnknown114=d.built;
        unit.mVariable.mUnknown115=d.dead;
        unit.mUnknown1A1=d.destroyed;
        unit.mAttacker=d.attacker?&attack:nullptr;
        unit.mNavigator=d.navigator?&nav:nullptr;
        unit.mSkirmishBase=d.skirmish?this:nullptr;
        unit.mUnit890.Set(d.other==2?&other:d.other?&unit:nullptr);
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        unit.mCommandQueue=d.queue?&queue:nullptr;
        cmd[0].mVariable.mType=EUnitCommandType(d.first);
        cmd[1].mVariable.mType=EUnitCommandType(d.second);
        if (d.linked) cmd[1].mLinked.emplace_back(&cmd[0]);
        cmd[0].mTarget.mType=STITARGET_Position;
        cmd[0].mTarget.mPosition={d.x,0,d.z};
        for (U j=0;j<d.count;++j) queue.mCommands.emplace_back(&cmd[j]);
    }
    void CheckAll(const Data& d) {
        Trace(unit.HasCategory(d.name));
        unit.mConstant.mBlueprint=&bp;
        Trace(unit.HasCategory(d.name));
        NotifyCommandIdle(unit);
        UpdateCommandSpeed(unit);
        Trace(CanNavigateToCommand(unit,cmd[0]));
        Parent task;
        task.mUnit=&unit;
        Trace(StopCommand(task)!=nullptr);
        Trace(task.mResult);
        Trace(unit.mVariable.mUnknown116);
        queue.mCommands.clear();
    }
};
} // namespace cmdnav

int main(int argc,char** argv) {
    return cmdnav::Cases<cmdnav::Native>(argc,argv);
}
