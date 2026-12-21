#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CommandFire.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/NavigationGoal.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"
#include "cmdfire_fixture.h"
extern "C" {
#include <lua.h>
}

namespace cmdfire {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Attacker : IAiAttacker {
    RWeaponBlueprint bp[3];
    mutable UnitWeapon weapon[3];
    unsigned WeaponCount() const override { Show(0x200);return 4; }
    UnitWeapon* WeaponAt(unsigned i) const override {
        Show(0x210+i);
        return i?&weapon[i-1]:nullptr;
    }
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    Attacker(Spec& spec,const Data& d)
        : bp{{"a",&spec},{"b",&spec},{"c",&spec}} {
        for (int i=0;i<3;++i) {
            auto& w=weapon[i];
            w.mBlueprint=&bp[i];
            w.mAttributes.mMinRadius=d.min;w.mAttributes.mMaxRadius=d.max;
            w.mEnabled=d.enabled;
            bp[i].mManualFire=i!=0;
            bp[i].mNukeWeapon=i==0 || (i==2 && d.match);
            bp[i].mAntiNukeWeapon=i==1;
            bp[i].mRequiresAmmo=d.ammo;
        }
    }
};
struct Silo : IAiSiloBuild {
    int count=0;
    int Ammo(int slot) override { Show(0x100+slot);return count; }
    bool Full(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
};
struct Navigator : IAiNavigator {
    int status;
    explicit Navigator(int n) : status(n) {}
    void AbortMove(bool stop) override { Show(0x810+stop); }
    EAiNavigatorStatus GetStatus() const override { Show(0x800);return EAiNavigatorStatus(status); }
    bool SetGoal(const NavigationGoal& goal,bool option) override {
        Require(!option);
        int values[9]{};
        std::memcpy(values,&goal,sizeof values);
        TraceGoal(values);
        return true;
    }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
static int Event(lua_State* L) {
    Require(lua_gettop(L)==1 && lua_istable(L,1));
    Show(0x300);
    return 0;
}
struct Parent : CCommandTask {
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskActions {
    ScriptState vm;
    Sim sim;
    Spec spec;
    Army army;
    RUnitBlueprint bp{"launcher",&spec};
    Unit unit{&sim};
    Entity ref{&sim};
    CUnitMotion motion{unit};
    Attacker attacker;
    Navigator nav;
    Silo silo;
    Parent parent;
    SCommandTarget target;
    std::unique_ptr<CUnitFireAtTask> task;
    UnitWeapon* selected=nullptr;
    static void Init() {
        UnitWeapon::RegisterReflection();
        UnitWeapon w;
        auto* t=w.GetClass();
        auto r=w.GetDerivedObjectRef();
        Require(t==gpg::RTYPE_Of<UnitWeapon>() && r.mType==t && r.mObj==&w);
        Require(!std::strcmp(t->GetName(),"UnitWeapon"));
        Require(gpg::REF_UpcastStatic(r,gpg::RTYPE_Of<CScriptEvent>()).mObj==static_cast<CScriptEvent*>(&w));
        try { RequireCommandActions(nullptr);std::abort(); }
        catch (const std::logic_error&) {}
    }
    static void Finish() {}
    void AdjustDestination(Unit& u,gpg::Vector3& p,gpg::Rect2f& rect,bool flag,bool reserve) override {
        Require(&unit==&u && !reserve);
        Require(!rect.x0 && !rect.y0 && !rect.x1 && !rect.y1);
        Adjust(p.x,p.y,p.z,flag);
    }
    void SetWeaponTarget(UnitWeapon& weapon,const SCommandTarget& t) noexcept override {
        Require(&weapon==selected);
        Show(0x500+t.mType);Point(t.mPosition.x,t.mPosition.y,t.mPosition.z);
    }
    void FireWeapon(UnitWeapon& w) override { Require(&w==selected); Show(0x700); }
    explicit Native(const Data& d) : attacker(spec,d),nav(d.status) {
        auto* L=vm.Get();
        CScriptObject::Register(L);
        lua_newtable(L);
        lua_pushcfunction(L,Event);
        lua_setfield(L,-2,"OnNukeLaunched");
        Require(unit.CScriptObject::Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        sim.mCommandActions=this;
        for (auto& w:attacker.weapon) w.mUnit=&unit;
        unit.mConstant.mBlueprint=&bp;
        unit.mArmy=&army;
        unit.mUnitMotion=d.motion?&motion:nullptr;
        unit.mAttacker=d.attack?&attacker:nullptr;
        unit.mNavigator=d.nav?&nav:nullptr;
        unit.mSiloBuild=d.silo?&silo:nullptr;
        unit.mVariable.mUnknown117=d.alt;
        army.mVariable.mUnknown10C=d.army;
        bp.mFootprint.mSizeX=2;bp.mFootprint.mSizeZ=4;
        bp.mAltFootprint.mSizeX=bp.mAltFootprint.mSizeZ=3;
        unit.mVariable.mTransform28.position={3,2,-1};
        parent.mUnit=&unit;
        parent.mSim=&sim;
        parent.mResult=AIRESULT_Ignored;
    }
    void AmmoCheck(U i) {
        attacker.bp[1].mAntiNukeWeapon=i&1;
        silo.count=int(i%3)-1;
        Show(attacker.weapon[1].HasAmmo());
    }
    void Create(const Data& d) {
        target.mType=STITARGET_Position;
        target.mPosition={3+d.x,2+d.y,-1+d.z};
        target.mBone=7;target.mMobile=true;
        target.mEntity.Set(&ref);
        task.reset(CreateFireAtTask(parent,target));
        selected=task->mWeapon;
        Require(task->mParent==&parent && task->mResultOut==&parent.mResult && !parent.mResult);
        Require(ref.mWeakHead==&task->mTarget.mEntity && ref.mWeakHead->mNext==&target.mEntity);
        Require(!selected || selected==&attacker.weapon[2]);
        Show(task->mSilo);Show(task->mTarget.mBone);Show(task->mTarget.mMobile);
        Show(selected!=nullptr);
    }
    void Step(int state,int count,bool busy) {
        task->mUnknown24=state;
        unit.mUnitVariable.mUnknown20=busy?0x2001:1;
        silo.count=count;
        Show(task->Execute());Show(task->mUnknown24);Show(parent.mResult);
    }
    void Destroy() {
        task.reset();
        Show(U(unit.mUnitVariable.mUnknown20));
        Require(ref.mWeakHead==&target.mEntity);
        target.mEntity.Set(nullptr);
        Require(!ref.mWeakHead);
    }
};
} // namespace cmdfire
int main(int argc,char** argv) {
    return cmdfire::Cases<cmdfire::Native>(argc,argv);
}
