#include "cmdr_native.h"
#include "cmdr_active_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonEngineerSupport.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/WeaponBlueprint.h"

namespace cmdr {
struct Active : Native,IAiCommandILDispatch {
    struct BattleRules : porder::Rules {
        EntityCategory ParseCategory(const char* name) override {
            Check(!std::strcmp(name,"ALLUNITS -AIR"));
            EntityCategory out;
            out.mSet.Add(33);
            return out;
        }
    } battleRules;
    Battle s;
    PlatoonCommanderTask* task=nullptr;
    STIMap map{256,256};
    SpatialDB spatial{256,256};
    gpg::BitArray2D mask{256,256};
    BuildOccupancy space{map,mask,mask,&spatial};
    CAiReconDBImpl recon;
    ReconBlip blip;
    std::unique_ptr<SpatialEntry> entry;
    CInfluenceMap influence;
    AiSkirmishResourceManager local;
    RWeaponBlueprint weapon{"weapon",&catalog};
    CAiAttackerImpl attacker;
    CUnitCommandIL urgent;
    U observed=0;
    std::unique_ptr<RAbilityBlueprint> abilities[4];
    void Wake() override { ++wakes; }
    void DetachAll() override { std::abort(); }
    explicit Active(Battle b) : Native(b.Job()),s(b) {
        sim.mMap=&map;
        sim.mRules=&battleRules;
        sim.mOccupancy=&space;
        sim.mArmies={nullptr,&game.enemy,&game.army};
        game.army.mVariable.mFaction=s.Faction();
        game.army.SetUnitCap(100);
        game.army.mVariable.mSets[2].Add(1);
        game.army.mRecon=&recon;
        game.enemy.mConstant.mIndex=1;
        base.mResources=&local;
        base.mState->mUnitCounts["uim0002"]=s.Mode()==10?5:4;
        actor.mVariable.mTransform28.position=Vec(s.Position());
        actor.mVariable.mUnknown1C[0]=s.Health();actor.mVariable.mUnknown1C[1]=100;
        actor.mUnitVariable.mUnknown04[3]=s.Mode()==15?3072:3050;
        actor.mUnitVariable.mUnknown20=s.State()<0?0:1ll<<s.State();
        actor.mUnitVariable.mMovement=RULEUMT_Air;
        actor.mSkirmishItem=s.Busy()?&item:nullptr;
        auto& attrs=actor.GetAttributes();
        attrs.mCommandCaps=ERuleBPUnitCommandCaps(s.Caps());
        attrs.mValues[27]=attrs.mValues[28]=s.Range();
        types[0]->mGeneral.mMoveEnergyCost=0;
        types[0]->mGeneral.mJumpCooldown=2;
        actor.mCommandIL=&urgent;urgent.mUnit=&actor;actor.mDispatchIL=this;
        actor.mUnitVariable.mAbilities.resize(4);
        for (int i=0;i<4;++i) {
            auto& info=actor.mUnitVariable.mAbilities[i];
            abilities[i]=std::make_unique<RAbilityBlueprint>(s.Ability(i),&catalog);
            info.mBlueprint=abilities[i].get();
            info.mEnabled=s.Enabled(i);
            info.mBlueprint->mResourceId.mName=s.Ability(i);
            info.mBlueprint->mResource.mOnActivate.mSourceAmount=s.Energy(i);
            if (*s.Research(i)) {
                auto& d=game.army.mResearch[i];
                d.mName=s.Research(i);d.mFlags=s.Unlocked(i)?2:0;
            }
        }
        Run(game.vm,actorScript);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        weapon.mTargetPathType=PMT_Count;
        auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        gun->mBlueprint=&weapon;gun->mFlags7C=1;
        attacker.mUnit=&actor;actor.mAttacker=&attacker;

        auto& enemy=units[1];
        enemy.mArmy=&game.enemy;
        enemy.mVariable.mUnknown115=false;
        enemy.mVariable.mLayer=LAYER_Land;
        auto v=s.Goal();
        enemy.mVariable.mTransform28.position=Vec(v);
        if (s.Target()) {
            battleRules.empty.mSet.Add(33);
            recon.mBlips.emplace(2,&blip);
            entry=std::make_unique<SpatialEntry>(spatial,0x100,&enemy);
            entry->Update({{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}});
        }
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        influence.mCells.at(influence.Index(actor.GetPosition())).mObserved.at(1).mValues[6]=s.Threat();
        influence.mCells.at(influence.Index(enemy.GetPosition())).mObserved.at(1).mValues[3]=s.Land();
        platoon.mSquads[0]->mClass=SQUADCLASS_Attack;
    }
    void Begin() {
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_Commander;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonCommanderTask*>(root.mThread->mTaskTop);
        Check(task && !task->mReturning && task->mCommander.Get()==&actor);
        Check(platoon.mSquads[0]->mTargetPriorities.size()==1);
        Value(Bits(task->mRadius));
        std::printf("%s|%s|%s|%s\n",task->mHunkerId.c_str(),task->mOverchargeId.c_str(),
                    task->mEscapePodId.c_str(),task->mNanitesId.c_str());
        if (s.Current()) task->mTarget.Set(units+1);
        if (s.Removed()) WEAK_InvalidateAll(actor.IUnit::mWeakHead);
        task->mReturning=s.Returning();
        if (s.Mode()==47) task->mPhase=1;
    }
    void Next() {
        ++sim.mTick;
        for (auto& item:game.army.mResearch) item.second.mFlags=0;
        actor.mUnitVariable.mUnknown20=0;
        if (s.Mode()==21) actor.mVariable.mUnknown115=true;
    }
    void Tick() {
        auto result=task->Execute();
        std::printf("[%s] ",platoon.mText134.c_str());
        Value(result);Value(task->mPhase);Value(task->mReturning);
        Value(task->mHunker);Value(task->mOvercharge);Value(task->mEscapePod);Value(task->mRogueNanites);
        Value(task->mTarget.Get()==units+1);
        auto* top=task->mThread->mTaskTop;
        if (top==task) Value(0);
        else if (dynamic_cast<PlatoonEngineerBuildTask*>(top)) Value(7);
        else { Check(dynamic_cast<PlatoonEngineerAssistTask*>(top));Value(32); }
        Trace();
        Value(urgent.mCommands.size()-observed);
        while (observed<urgent.mCommands.size()) {
            auto* command=urgent.mCommands[observed++].Get();
            Check(command && command->mData.Push());
            lua_getfield(game.L,-1,"AbilityId");
            std::printf("%s ",lua_tostring(game.L,-1));
            lua_pop(game.L,2);
            Value(command->mVariable.mTarget.mType);
            Value(command->mVariable.mTarget.mEntity.value);
            delete command;
        }
        Run(game.vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",Result(game.vm).c_str());
        Check(!lua_gettop(game.L));
    }
};
// The original assumes there is a living commander and a home base.
// An incomplete platoon may occur during native teardown.
void Incomplete() {
    for (int kind:{0,1}) {
        Native d(Scenario{kind});
        {
            PlatoonCommanderTask empty(*d.platoon.mController);
            Check(!empty.mCommander.Get() && empty.Execute()==kTaskDone);
        }
        d.Close();
    }
    Active d(Battle{0});
    {
        PlatoonCommanderTask homeless(*d.platoon.mController);
        d.actor.mSkirmishBase=nullptr;
        Check(homeless.Execute()==kTaskDone);
    }
    d.Close();
}
} // namespace cmdr
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    cmdr::Incomplete();
    cmdr::Log log;
    gpg::GetLogBuffer()->AddTarget(&log);
    int result=cmdr::ActiveCases<cmdr::Active>(argc>1?std::atoi(argv[1]):576);
    gpg::GetLogBuffer()->RemoveTarget(&log);
    return result;
}
