#include "attacker_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace attackertest {
using namespace Moho;
struct Notice : Listener<EAiAttackerEvent> {
    U id;
    explicit Notice(U i) : id(i) {}
    void OnEvent(EAiAttackerEvent event) override { Event(id,event); }
};
struct Scheduled : CAcquireTargetTask {
    using CAcquireTargetTask::CAcquireTargetTask;
    int Execute() override { std::abort(); }
};
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    ScriptState state;
    lua_State* L=state.Get();
    Sim sim;
    Unit owner{&sim};
    Entity victim{&sim};
    RWeaponBlueprint bp[count]{{"A",&spec},{"B",&spec},{"C",&spec}};
    Notice first{1},second{2};
    ScopedWeakPtr<ManyToOneListener<EProjectileImpactEvent>> impact;
    ScopedWeakPtr<ManyToOneListener<ECollisionBeamEvent>> beam;
    CAiAttackerImpl attacker;
    void Attach(CScriptObject& object,const char* name) {
        lua_getglobal(L,name);
        Check(object.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
    }
    Native() {
        CScriptObject::Register(L);
        lua_settop(L,0);
        Check(!state.Run(setup,"@attacker"));
        Check(!attacker.Owner() && !attacker.PrimaryWeapon() && !attacker.WeaponCount());
        Check(!attacker.AttackEnabled() && !attacker.UsesMeleeRange() && !attacker.HasTarget());
        Check(!attacker.DesiredTarget().mType && attacker.DesiredTarget().mBone==-1);
        attacker.PushToLua(L);Check(lua_isnil(L,-1));lua_pop(L,1);
        Attach(owner,"owner");Attach(victim,"victim");Attach(attacker,"attacker");
        attacker.PushToLua(L);lua_getglobal(L,"attacker");
        Check(lua_rawequal(L,-1,-2));lua_pop(L,2);
        attacker.mUnit=&owner;owner.mAttacker=&attacker;
        owner.mConstant.mEntity.value=0x810011ee;
        for (U i=0;i<count;++i) {
            auto w=std::make_unique<UnitWeapon>();
            bp[i].mLabel=labels[i];
            w->InitializeAim(owner,bp[i],nullptr,i);
            Attach(*w,tables[i]);
            auto t=std::make_unique<Scheduled>(&attacker,w.get());
            Check(t->mUnit==&owner && t->mWeapon==w.get() && t->mAttacker==&attacker);
            attacker.Stage().NewThread(t.get(),false);
            attacker.mWeapons.push_back(std::move(w));
            attacker.mTargetTasks.push_back(std::move(t));
        }
        attacker.Subscribe(first);attacker.Subscribe(second);
        impact.Set(attacker.mTargetTasks[0].get());beam.Set(attacker.mTargetTasks[1].get());
    }
    void Validate() {
        {
            Scheduled temporary;
            ScopedWeakPtr<ManyToOneListener<EProjectileImpactEvent>> i(&temporary);
            ScopedWeakPtr<ManyToOneListener<ECollisionBeamEvent>> b(&temporary);
            Check(i.Get()==&temporary && b.Get()==&temporary);
        }
        Scheduled empty;
        Check(!empty.mUnit && !empty.mAttacker && !empty.mWeapon && !empty.mThread);
        Check(CAcquireTargetTask::InstanceCount()==4 && attacker.Owner()==&owner);
        Check(attacker.WeaponCount()==count && !attacker.WeaponAt(count) && !attacker.WeaponAt(~0u));
        Check(attacker.WeaponByLabel("Laser")==attacker.WeaponAt(0));
        Check(attacker.WeaponByLabel(std::string("Laser\0extra",11))==attacker.WeaponAt(0));
        Check(attacker.WeaponByLabel(labels[1])==attacker.WeaponAt(1));
        Check(!attacker.WeaponByLabel("laser"));
        attacker.OnDestroy();attacker.OnHaltFire();Events();
    }
    void Events() {
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf("[%s]",lua_tostring(L,-1));
        lua_pop(L,1);
        lua_pushliteral(L,"");lua_setglobal(L,"result");
    }
    void Trace() {
        Print(U(attacker.HasTarget())+2*U(attacker.AttackEnabled())+4*U(attacker.UsesMeleeRange()));
        Print(U(attacker.mEvent));Print(U(attacker.mRetryTicks));
        auto* body=attacker.WeaponAt(1);
        auto* target=attacker.BodyTarget(body);
        Print((target?4u:0u)+U(body->mIndex));
        if (target) Check(target==&body->mTarget);
        for (auto& t:attacker.mTargetTasks) {
            Print(U(t->mWeapon->mTarget.mType));Print(U(t->mThread->mPending));
            Print(U(t->mThread->mWaiting));
        }
    }
    void Run(const Sample& s) {
        attacker.SetPrimaryWeapon(attacker.WeaponAt(s.primary));
        auto* previous=attacker.PrimaryWeapon();
        attacker.SetPrimaryWeapon(nullptr);Check(previous==attacker.PrimaryWeapon());
        Print(previous?U(previous->mIndex)+1:0u);
        attacker.SetAttackEnabled(s.Bit(2));attacker.mMelee=s.Bit(3);
        attacker.SetRetryTicks(int(s.flags));
        if (s.Bit(4)) attacker.ResetEvent();
        attacker.SetEvent(EAiAttackerEvent(s.event));
        attacker.SetEvent(EAiAttackerEvent(s.event));
        for (U i=0;i<count;++i) {
            auto* w=attacker.WeaponAt(i);
            w->mEnabled=s.Bit(5+i);
            w->mTarget.mType=(s.mode+i)%3;
            w->mTarget.mEntity.Set(w->mTarget.mType==1?&victim:nullptr);
            bp[i].mSlavedToBody=s.Bit(28+i);
            bp[i].mNeedPrep=s.Bit(8+i);bp[i].mManualFire=s.Bit(11+i);
            bp[i].mAutoInitiateAttackCommand=s.Bit(17+i);bp[i].mTargetCheckInterval=s.seconds;
            auto& t=*attacker.mTargetTasks[i];
            t.Wake(53,false);
            if (s.Bit(20+i)) t.mThread->StartWaiting();
            attacker.SetTargetTaskWaiting(*w,s.Bit(24+i));
        }
        Trace();
        SCommandTarget target;
        target.mType=s.type==3?1:s.type;
        target.mEntity.Set(s.type==1?&victim:nullptr);
        target.mPosition={float(s.index),1,2};target.mMobile=true;
        attacker.SetDesiredTarget(target);
        Check(attacker.DesiredTarget()==target);
        Trace();
        if (s.Bit(27)) attacker.ClearTarget();
    }
    void Digest() {
        U words[4]{};sim.mSync.Final(words);
        for (U word:words) Print(word);
        attacker.mTargetTasks.clear();
        Check(!impact.Get() && !beam.Get());
    }
    static void Finish() { Check(!CAcquireTargetTask::InstanceCount() && !TaskInstanceCount()); }
};
} // namespace attackertest
int main(int argc,char** argv) { return attackertest::Cases<attackertest::Native>(argc,argv); }
