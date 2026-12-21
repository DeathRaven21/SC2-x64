#include "recon_target_host.h"
#include "shield_silo_fixture.h"
#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonSilo.h"

namespace shieldSilo {
using namespace aibrain64;
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        EntityCategory ParseCategory(const char* name) override {
            Check(!std::strcmp(name,"STRUCTURE SHIELD"));
            std::printf("S");
            EntityCategory cat;
            for (int i=1;i<N;++i) cat.mSet.Add(32+i);
            return cat;
        }
    } rules;
    CAiSiloBuildImpl silo;
    HeightMap elevation{128,128};
    STIMap ground{elevation};
    std::uint8_t region[128*128]{},cost[128*128]{};
    PathGrid r{128,128,{0,0},region},c{128,128,{0,0},cost};
    PathGrids paths;
    CInfluenceMap influence;
    PlatoonShieldMelterTask* task=nullptr;
    explicit Driver(Case t) : reconTarget::Native(t.Scene()) {
        sim.mRules=&rules;
        sim.mMap=&ground;
        sim.mPathGrids=&paths;
        paths.regions.resize(8,&r);paths.costs.resize(8,&c);
        std::memset(region,1,sizeof region);
        if (t.Blocked()) std::memset(cost,255,sizeof cost);
        for (int i=0;i<129*129;++i) elevation.Data()[i]=i%247;
        sim.mArmies={&game.army,&game.enemy,&game.army};
        game.enemy.mConstant.mIndex=1;game.army.mVariable.mSets[2].Add(1);
        game.army.mVariable.mSets[1].Add(2);
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        for (int i=0;i<2;++i) influence.mCells[i].mObserved[1].mValues[9]=t.Economy(i);
        influence.mCells[0].mObserved[2].mValues[6]=t.Friendly();
        game.army.mVariable.mUnknown16C=t.Rush()?30:0;
        bp.mNukeWeapon=t.Armed();bp.mAmmo.mMassCost=t.Cost(true);bp.mAmmo.mEnergyCost=t.Cost(false);
        auto* gun=attacker.mWeapons.front().get();
        gun->mEnabled=true;gun->mAttributes.mMaxRadius=t.Range();
        types[0]->mAI.mGuardScanRadius=t.Range();
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed()?~0u:0);
        actor.mVariable.mTransform28.position={8,4,8};
        for (int i=1;i<N;++i) units[i].mVariable.mUnknown64=i>t.Complete()?.5f:1.f;
        silo.mUnit=&actor;silo.mInfo[2]={gun,t.Full()?2:0,2};
        actor.mSiloBuild=&silo;
        if (t.Busy()) Check(silo.Build(2));
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_ShieldMelter;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonShieldMelterTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(Bits(task->mRange));Value(Bits(task->mRadius));
        Value(task->mLauncher.Get()==&actor);Value(task->mWeapon.Get()==gun);
        actor.mVariable.mUnknown115=t.Destroyed();
    }
    int Step() {
        int result=task->Execute();
        Value(result);Value(task->mPhase);
        Report();
        return result;
    }
    void Finish() {
        Close();
        Check(!attacker.mWeapons.front()->mWeakHead);
        actor.mSiloBuild=nullptr;
        U digest[4]{};sim.mSync.Final(digest);
        for (auto v:digest) Value(v);
    }
};
} // namespace shieldSilo

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return shieldSilo::Cases<shieldSilo::Driver>(argc>1?std::atoi(argv[1]):768);
}
