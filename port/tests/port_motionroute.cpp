#include "motionroute_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"

namespace motionroute {
using namespace Moho;
struct Native {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    struct Weapons : IAiAttacker {
        mutable UnitWeapon w;
        unsigned WeaponCount() const override { return 1; }
        UnitWeapon* WeaponAt(unsigned i) const override { Check(!i);return &w; }
        void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    } attacker;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint bp{"hull",&spec};
    RWeaponBlueprint gun{"turret",&spec};
    Unit unit;
    CUnitMotion motion{unit};
    VTransform pose{};
    static VTransform Make(Pose p) {
        auto q=p.rotation;
        return {{q.w,q.x,q.y,q.z},p.position};
    }
    void Begin(const Data& d) {
        pose=Make(d.pose);
        unit.mVariable.mTransform28=pose;
        unit.mVariable.mUnknown114=d.building;
        unit.mConstant.mBlueprint=&bp;
        unit.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.movement);
        unit.mNavigationAgent=d.present ? &agent:nullptr;
        unit.mAttacker=d.armed ? &attacker:nullptr;
        bp.mAI.mAttacker.mAttackAngle=d.options.angle;
        bp.mPhysics.mLayerTransitionDuration=d.duration;
        gun.mSlavedToBody=d.slaved;
        gun.mSlavedToBodyArcRange=d.options.arc;
        attacker.w.mBlueprint=&gun;
        attacker.w.mTarget.mType=d.valid ? STITARGET_Position:STITARGET_None;
        attacker.w.mTarget.mPosition=d.target;
        agent.mPosition=d.agent;
        agent.mPositionFlags=d.flags;
        agent.mHeading=d.heading;
        agent.mCurrentHeading=d.current;
        motion.mGroundNormal=d.normal;
        motion.mDirection=d.direction;
        motion.mTurningToTarget=d.turning;
        motion.mUnknown90=d.updating;
        motion.mTransitionTick=d.tick;
        motion.mTransitionStart=Make(d.start);
        motion.mTransitionEnd=Make(d.end);
    }
    void Tick() {
        bool result=motion.ApplyNavigation(pose);
        unit.mVariable.mTransform28=pose;
        auto q=pose.rotation;
        Trace(result,{{q.w,q.x,q.y,q.z},pose.position},agent.mHeading,motion.mDirection,
              motion.mTransitionTick,motion.mUnknown90,motion.mTurningToTarget);
    }
};
} // namespace motionroute
int main(int argc,char** argv) {
    return motionroute::Run<motionroute::Native>(argc>1 ? std::atoi(argv[1]):4096);
}
