#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"
#include "attackselection_fixture.h"

namespace attackselection {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory benign;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"BENIGN"));return benign;
    }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
static void Set(EntityCategory& c,U mask) {
    c={};
    for (U i=0;i<count;++i) if ((mask>>i)&1) c.mSet.Add(i);
}
struct Native {
    Rules rules;
    Army army,foes[3];
    CAiReconDBImpl recon;
    HeightMap heights{16,16};
    STIMap map{heights};
    Sim sim;
    RUnitBlueprint body{"actor",&rules};
    RWeaponBlueprint bp{"test",&rules};
    std::unique_ptr<RUnitBlueprint> bodies[count];
    Unit owner{&sim},targets[count];
    ReconBlip blips[count];
    Entity* entries[count]{};
    CUnitMotion motion{owner};
    CAiAttackerImpl a;
    UnitWeapon* w;
    gpg::managed_fastvector_n<ScopedWeakPtr<Entity>,2> list;
    Native() {
        std::fill_n(heights.Data(),17*17,384);
        sim.mRules=&rules;sim.mMap=&map;
        owner.mConstant.mBlueprint=&body;owner.mArmy=&army;owner.mAttacker=&a;
        owner.mVariable.mTransform28.position={8,3,8};
        army.mRecon=&recon;army.mVariable.mSets[ALLIANCE_Enemy].Add(1);
        for (U i=0;i<3;++i) foes[i].mConstant.mIndex=i;
        a.mUnit=&owner;
        for (U i=0;i<3;++i) a.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        a.SetPrimaryWeapon(a.WeaponAt(1));w=a.WeaponAt(0);
        w->InitializeAim(owner,bp,nullptr,0);w->mFlags7C=127;
        w->mAttributes.mMaxHeightDiff=50;w->mAimDirection={};
        for (U j=0;j<count;++j) {
            bodies[j]=std::make_unique<RUnitBlueprint>("target",&rules);bodies[j]->mBlueprintOrdinal=int(j);
            targets[j].mConstant.mEntity.value=j;
            blips[j].mSource.Set(&targets[j]);blips[j].mPerArmy.resize(1);
        }
    }
    void CheckVector() {
        std::vector<Entity*> refs;
        refs.reserve(12);
        refs.push_back(&targets[0]);
        refs.insert(refs.end(),2,&targets[1]);
        refs.insert(refs.begin()+1,1,&targets[0]);
        refs.insert(refs.end()-1,3,&targets[1]);
        Check(refs.size()==7);
        for (U i=0;i<7;++i) Check(refs[i]==&targets[i<2?0:1]);
    }
    void Prepare(const Sample& s) {
        list.resize(s.length);
        recon.mBlips.clear();
        for (U j=0;j<count;++j) {
            auto& t=s.targets[j];
            auto* e=entries[j]=t.blip ? static_cast<Entity*>(&blips[j]):&targets[j];
            recon.mBlips.emplace(j,t.missing ? nullptr:&blips[j]);blips[j].mPerArmy[0].mFlags=t.flags;
            e->mVariable.mTransform28.position={t.x,t.y,t.z};e->mVariable.mLayer=ELayer(t.layer);
            e->mPendingCoords=e->mVariable.mTransform44=e->mVariable.mTransform28;
            e->mSim=&sim;e->mConstant.mBlueprint=bodies[j].get();
            e->mArmy=t.army>2?nullptr:&foes[t.army];e->mParent.Set(t.parent?&owner:nullptr);
            e->mVariable.mUnknown18=t.excluded?2:0;e->mVariable.mUnknown114=t.building;
            e->mVariable.mUnknown115=t.dead;e->mUnknown1A1=t.destroyed;
            if (j<s.length) list[j].Set(e);
        }
        Set(rules.benign,s.benign);
        owner.mUnitMotion=s.motion?&motion:nullptr;
        owner.mUnitVariable.mUnknown20=s.attacking?8:0;
        auto& ai=body.mAI.mAttacker;
        ai.mNeedUnpack=s.unpack;ai.mRelocateToFire=s.relocate;ai.mRequireFiringTrajectory=s.check;
        bp.mHeadingArcRange=s.arc;bp.mAutoInitiateAttackCommand=s.initiate;bp.mSlavedToBody=s.manualArc;
        bp.mPrefersNonPrimaryWeaponTarget=s.latch;bp.mPrefersUniqueTarget=s.prefer;
        bp.mRequiresUniqueTarget=s.unique;bp.mValidateFiringTrajectory=s.validate;
        w->mAttributes.SetMinRadius(s.min);w->mAttributes.SetMaxRadius(s.max);
        w->mAttributes.mOffset.x=float(s.offset);w->mTargetPriorities.resize(s.levels);
        for (U i=0;i<s.levels;++i) Set(w->mTargetPriorities[i],s.masks[i]);
        w->mBlackList.resize(s.blocked<count?1:0);
        if (s.blocked<count) w->mBlackList[0].mEntity.Set(entries[s.blocked]);
        auto ptr=[&](U i){return i<count?entries[i]:nullptr;};
        w->mTarget.mEntity.Set(ptr(s.curr));
        a.WeaponAt(1)->mTarget.mEntity.Set(ptr(s.secondary));
        a.WeaponAt(2)->mTarget.mEntity.Set(ptr(s.third));
    }
    void Choose(const Sample& s,bool directional) {
        a.mRetryTicks=12;w->mTrajectoryClear=true;
        auto* result=owner.mAttacker->ChooseTarget(*w,list,s.radius,directional);
        U j=0;
        while (j<count && entries[j]!=result) ++j;
        Check(j<count || !result);
        std::printf("%u,%u,%u ",j,U(a.mRetryTicks),U(w->mTrajectoryClear));
    }
};
} // namespace attackselection
int main(int argc,char** argv) { return attackselection::Cases<attackselection::Native>(argc,argv); }