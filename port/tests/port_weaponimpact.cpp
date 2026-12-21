#include "weaponimpact_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"

namespace impacttest {
using namespace Moho;
struct Scheduled : CAcquireTargetTask {
    using CAcquireTargetTask::CAcquireTargetTask;
    int Execute() override { std::abort(); }
};

struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RWeaponBlueprint bp{"test",&spec};
    Sim sim;
    Unit owner{&sim};
    Entity desired{&sim},current{&sim};
    CUnitMotion motion{owner};
    CAiAttackerImpl attacker;
    UnitWeapon spare;
    ManyToOneBroadcaster<EProjectileImpactEvent> p,q;
    ManyToOneBroadcaster<ECollisionBeamEvent> beam;
    UnitWeapon* w;
    CAcquireTargetTask* t;
    Native() {
        owner.mConstant.mEntity.value=0x81000001;
        desired.mConstant.mEntity.value=0x82000002;
        current.mConstant.mEntity.value=0x83000003;
        attacker.mUnit=&owner;owner.mAttacker=&attacker;
        w=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>()).get();
        Check(!w->IsManual() && w->mTargetPriorities.empty());
        w->InitializeAim(owner,bp,nullptr,0);
        w->mEnabled=false;
        t=attacker.mTargetTasks.emplace_back(std::make_unique<Scheduled>(&attacker,w)).get();
        attacker.Stage().NewThread(t,false);
        attacker.Monitor(spare,&p);Check(!p.Get());
        attacker.Monitor(*w,&p);attacker.Monitor(*w,&q);
        attacker.Monitor(spare,&q);Check(q.Get()==t && p.Get()==t);
        p.Set(nullptr);Check(!p.Get() && q.Get()==t);
        p.Set(t);q.Set(nullptr);Check(!q.Get() && p.Get()==t);
        attacker.Monitor(*w,&beam);Check(beam.Get()==t);
        beam.Set(nullptr);Check(!beam.Get());beam.Set(t);
        Check(w->mUnit==&owner && p.Get()==t && beam.Get()==t);
        w->mMissCount=-1;w->IncrementMissCount();Check(!w->mMissCount);
        w->IncrementMissCount();w->ResetMissCount();Check(!w->mMissCount);
    }
    void Prepare(const Sample& s) {
        t->Wake(1,false);w->ClearBlacklist();
        w->mTarget.mType=STITARGET_Entity;
        w->mTarget.mEntity.Set(s.Bit(0)?&current:nullptr);
        attacker.mDesired.mType=STITARGET_Entity;
        attacker.mDesired.mEntity.Set(s.Bit(1)?&desired:nullptr);
        attacker.mRetryTicks=6;
        owner.mUnitMotion=s.Bit(2)?&motion:nullptr;
        owner.mVariable.mTransform44.position.x=s.Delta(10);
        desired.mVariable.mTransform44.position.x=s.Delta(11);
        current.mVariable.mTransform44.position.x=s.Delta(12);
        desired.mVariable.mLayer=s.Bit(13)?LAYER_Air:ELayer(1);
        current.mVariable.mLayer=s.Bit(15)?LAYER_Air:ELayer(1);
        w->mIndex=int(s.index);w->mMissCount=int(s.misses);w->mAimCounter=s.shots;
        bp.mAttackGroundTries=int(s.tries);bp.mManualFire=s.Bit(16);
        bp.mReTargetOnMiss=s.Bit(14);w->mTrajectoryClear=s.Bit(17);
        w->mAimDirection={float(s.index),s.Delta(10),s.Delta(12)};
        Print(w->mAimDirection);Print(U(w->mIndex));Print(U(!w->mIndex));
        Print(U(w->mTrajectoryClear));Print(U(w->IsManual()));
    }
    void Event(U mode,U event) {
        if (!mode) p.Notify(EProjectileImpactEvent(event));
        else if (mode==1) beam.Notify(ECollisionBeamEvent(event));
        else t->Miss();
        Print(U(w->mMissCount));Print(U(attacker.mRetryTicks));Print(U(w->mTarget.mType));
        Print(U(w->mTarget.IsValid()));Print(U(w->mTarget.mEntity.Get()==&current));
        Print(U(t->mThread->mWaiting));Print(U(w->TriedGroundTarget()));
        Print(U(w->mBlackList.size()));Print(w->mBlackList.empty()?0u:U(w->mBlackList[0].mTicks));
    }
    void Digest() {
        U words[4]{};sim.mSync.Final(words);
        for (U word:words) Print(word);
        attacker.mTargetTasks.clear();
        Check(!p.Get() && !beam.Get());
    }
};
} // namespace impacttest
int main(int argc,char** argv) { return impacttest::Cases<impacttest::Native>(argc,argv); }