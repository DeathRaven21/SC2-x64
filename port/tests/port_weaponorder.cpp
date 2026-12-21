#include "weapon_script.h"
#include "weaponorder_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/CommandFire.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"

namespace weaponorder {
using namespace Moho;
struct Native : weaponvm::Script {
    struct Host : CommandTaskActions {
        void AdjustDestination(Unit&,gpg::Vector3&,gpg::Rect2f&,bool,bool) override { std::abort(); }
    } host;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Attacker : IAiAttacker {
        UnitWeapon* primary=nullptr;
        unsigned WeaponCount() const override { return 1; }
        UnitWeapon* WeaponAt(unsigned i) const override { Check(!i);return primary; }
        void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
        UnitWeapon* PrimaryWeapon() const override { return primary; }
    } attacker;
    struct Parent : CCommandTask {
        int Execute() override { std::abort(); }
    } parent;
    RWeaponBlueprint bp{"test",&spec};
    STIMap map{8,8};
    Sim sim;
    Unit owner{&sim};
    CTaskStage stage;
    Native() : Script(setup) {
        auto* L=state.Get();
        lua_getglobal(L,"owner");
        Check(owner.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        owner.mConstant.mEntity.value=0x80000003;
        owner.mAttacker=&attacker;attacker.primary=&weapon;
        sim.mMap=&map;
        parent.mUnit=&owner;parent.mSim=&sim;
        bp.mNukeWeapon=bp.mManualFire=true;
        bp.mMinRadius=0;bp.mMaxRadius=10;
        weapon.InitializeAim(owner,bp,nullptr,0);
        weapon.mFlags7C=127;
    }
    void Begin(const Order& order) {
        owner.mUnknown9B2=false;
        owner.mUnitVariable.mUnknown20=order.knockback ? 1LL<<UNITSTATE_InKnockback:0;
        sim.mCommandActions=order.useHost ? &host:nullptr;
        weapon.mEnabled=!order.disabled;
        parent.mResult=AIRESULT_Ignored;
        SCommandTarget target(gpg::Vector3{order.x,1,order.z});
        auto* task=CreateFireAtTask(parent,target);
        Check(task->mWeapon==&weapon);
        stage.NewThread(task,true);
    }
    void Tick(bool busy) {
        auto& flags=owner.mUnitVariable.mUnknown20;
        flags=(flags&~0x2000LL)|(busy?0x2000:0);
        stage.Tick();
    }
    void Trace() {
        Print(U(parent.mResult));Print(weapon.mAimCounter);
        Print(U(owner.mUnknown9B2)+2*U(owner.HasState(UNITSTATE_Busy))+4*U(weapon.mTarget.mType));
        auto p=weapon.mTarget.mPosition;
        Print(p.x);Print(p.y);Print(p.z);
    }
    void Cancel() { stage.DestroyThreads(); }
    void Digest() {
        unsigned words[4]{};
        sim.mSync.Final(words);
        for (auto word:words) Print(word);
    }
};
} // namespace weaponorder
int main(int argc,char** argv) { return weaponorder::Cases<weaponorder::Native>(argc,argv); }
