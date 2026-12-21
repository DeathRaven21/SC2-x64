#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitAnimationMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "unitdeath_fixture.h"
extern "C" {
#include <lua.h>
}

#include "../src/moho/AnimTree.h"
namespace unitdeath {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 9; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    EntityCategory category[2];
    const EntityCategory& LookupCategory(const char* key) const override {
        auto k=Category(key);Show(0x40+k);return category[k];
    }
    RAnimPackBlueprint* FindAnimPack(const RResId& id) override {
        Show(0x50);return id.mName=="pack"?reinterpret_cast<RAnimPackBlueprint*>(1):nullptr;
    }
    RRawAnimBlueprint* FindRawAnim(const RResId& id) override {
        Show(0x51);return id.mName=="raw"?reinterpret_cast<RRawAnimBlueprint*>(2):nullptr;
    }
};
struct Army : SimArmy {
    CArmyStats data;
    CInfluenceMap map;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { Show(0x30);return nullptr; }
    CArmyStats* GetStats() override { Show(0x20+mConstant.mIndex);return &data; }
    void Trace(const RUnitBlueprint& bp) {
        for (auto* name:stats) {
            auto* p=data.Find(name);
            Show(p?U(p->mValue.load()):0);
            Show(p && !p->mByBlueprint.empty()?Bits(p->mByBlueprint.at(&bp)):0);
        }
    }
};
struct Attack : IAiAttacker {
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void OnHaltFire() override { Show(0x10); }
};
struct Transport : IAiTransport {
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
    void Detach(Unit* victim) override { Check(!victim->IsDead());Show(0x11); }
    UnitSet DetachAll(bool mode) override { Check(mode);Show(0x12);return {}; }
};
struct Base : AiSkirmishBase {
    void UnitIdle(Unit&) override { std::abort(); }
    void UnitDestroyed(Unit& u) override { Check(u.IsDead());Show(0x13); }
};
struct Native : CommandTaskActions {
    const Sample& q;
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RUnitBlueprint bp{"target",&rules};
    STIMap map{16,16};
    Sim sim;
    Army army[2];
    Attack attack;
    Transport transport;
    Base base;
    CAnimTree state;
    UnitAnimationMap clips;
    Unit actors[5];
    Unit& u=actors[0];
    CUnitCommand queued[3],cmd;
    CUnitCommandQueue queue{&u},alt{&u};
    CUnitCommandIL list{&u};
    explicit Native(const Sample& data):q(data) {
        sim.mRules=&rules;sim.mMap=&map;sim.mCommandActions=this;
        if (q.command) rules.category[0].mSet.Add(9);
        if (q.experimental) rules.category[1].mSet.Add(9);
        bp.mEconomy.mMassValue=12.75f;bp.mEconomy.mEnergyValue=33.25f;
        bp.mGeneral.mExperienceTable="table";bp.mGeneral.mExperienceType=ERuleBPUnitExperienceType(q.mode);
        bp.mGeneral.mTrackedDamageDecayThreshold=5;
        bp.mGeneral.mExperienceDistanceThreshold=10;
        SIM_RegisterVariables();
        dynamic_cast<TSimConVar<bool>&>(*CSimConCommand::Find("NoDamage")).Get(sim)=q.noDamage;
        bp.mGeneral.mExperienceValue=17;
        army[0].mConstant.mIndex=0;army[1].mConstant.mIndex=1;
        army[0].mInfluenceMap=&army[0].map;army[0].map.mLocations[12]=0;
        if (q.enemy) army[0].mVariable.mSets[ALLIANCE_Enemy].Add(1);
        CScriptObject::Register(L);
        Check(!vm.Run(script,"@unitdeath"));Check(!vm.Run(q.setup.c_str(),"@settings"));
        // The other runner checks the exception frames separately.
        if (q.n%19==0) Check(!vm.Run("victim.OnKilled=function() missing() end","@failure"));
        if (q.n%29==2) Check(!vm.Run("victim.GetDeathAnimOverride=function() missing() end","@failure"));
        for (U i=0;i<5;++i) {
            auto& a=actors[i];
            a.mConstant.mBlueprint=&bp;a.mArmy=&army[i==1];a.mSim=&sim;
            a.mConstant.mEntity.value=12+i;a.GetAttributes().mValues[26]=1.5f;
            lua_getglobal(L,roles[i]);
            Check(a.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
        if ((q.link&1) || q.link==4) u.mUnit77C.Set(&actors[2]);
        if ((q.link&2) || q.link==4) u.mParent.Set(&actors[2]);
        if (q.link!=4) actors[2].mTransport=&transport;
        for (U i=0;i<q.children;++i) u.mAttachedEntities.emplace_back(&actors[3+i]);
        if (q.attacker) u.mAttacker=&attack;
        if (q.transport) u.mTransport=&transport;
        if (q.base) u.mSkirmishBase=&base;
        u.mVariable.mUnknown1C[0]=q.hp;u.mVariable.mUnknown1C[1]=120.f;
        u.mUnitVariable.mUnknown04[1]=q.blocked;u.GetAttributes().mValues[25]=q.factor;
        u.mVariable.mTransform28.position={q.x,4,q.z};
        u.mVariable.mUnknown115=q.dead;u.mVariable.mUnknown114=q.building;
        u.mVariable.mUnknown64=q.progress;u.mUnitVariable.mUnknown20=0x1600000000ll;
        if (q.animation) u.mUnitAnimation=&state;
        clips.Declare("death_normal");
        if (q.clips) u.mAnimationMap=&clips;
        if (q.loaded) clips.Find("death_normal")->at(1).mKind=UnitAnimationSlot::Raw;
        queue.mDirty=alt.mDirty=false;
        if (q.queue) {
            u.mCommandQueue=&queue;u.mAlternateQueue=&alt;u.mCommandIL=&list;
            for (U i=0;i<3;++i) {
                queued[i].mUnits.Insert(&u);
                (i?alt:queue).mCommands.emplace_back(queued+i);
            }
            list.Append(&cmd);
        }
    }
    U Layer() { return clips.Find("death_normal")->at(1).mKind; }
    bool CostumeAnimation(CAnimTree& obj,const char* event,int a,const char* cause,int b) override {
        Check(&obj==&state && !std::strcmp(event,"Killed") && a==-1 && b==-1 && !std::strcmp(cause,q.reason));
        Check(u.IsDead() && u.mUnknown9B1);
        Show(0x60+Layer());return true;
    }
    using CommandTaskActions::Kill;
    void Kill() {
        Entity* by=q.killer==3?nullptr:&actors[q.killer];
        RequireCommandActions(&sim).Kill(u,by,q.reason,q.ratio);
        Trace();
    }
    void Hit(U id,U tick,float amount) {
        sim.mTick=int(tick);
        u.TakeDamage(actors+id,amount,q.reason);
        Show(Bits(u.mVariable.mUnknown1C[0]));Show(u.mTrackedDamage.size());
        for (auto& item:u.mTrackedDamage) {
            Show(U(item->mSource.Get()-actors));Show(Bits(item->mAmount));Show(item->mTick);
        }
        Trace();
    }
    void Trace() {
        Show(u.IsDead()+2*u.mVariable.mUnknown116+4*u.mUnknown9B1+8*bool(u.mUnit77C.Get()));
        Show(U(u.mUnitVariable.mUnknown20>>32));Show(Layer());
        Show(queue.mDirty+2*alt.mDirty);Show(queue.mCommands.size());Show(alt.mCommands.size());
        for (auto& c:queued) Show(c.mUnits.mMembers.size());
        Show(list.mCommands.size());Show(bool(cmd.mWeakHead));Show(army[0].map.mLocations.size());
    }
    void Output() {
        for (auto& a:army) a.Trace(bp);
        for (auto& a:actors) Show(a.mUnitVariable.mUnknown18);
        Check(!lua_gettop(L));lua_getglobal(L,"result");
        std::puts(lua_tostring(L,-1));lua_settop(L,0);
    }
};
} // namespace unitdeath
int main(int argc,char** argv) { return unitdeath::Cases<unitdeath::Native>(argc,argv); }
