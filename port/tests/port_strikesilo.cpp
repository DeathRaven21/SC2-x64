#include "cmdr_native.h"
#include "strike_silo_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonSilo.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/WeaponBlueprint.h"

namespace strikeSilo {
using namespace aibrain64;
using cmdr::Vec;
struct Driver : cmdr::Native {
    struct Rules : porder::Rules {
        Case t{};
        EntityCategory ParseCategory(const char* name) override {
            EntityCategory out;
            if (t.Matches(name)) out.mSet.Add(36);
            return out;
        }
    } rules;
    AiSkirmishResourceManager local{sim};
    CPlatoon peer;
    CAiSiloBuildImpl silos[4];
    CAiAttackerImpl attackers[4];
    std::unique_ptr<RWeaponBlueprint> weapons[4][2];
    CAiReconDBImpl recon;
    ReconBlip blip;
    SpatialDB spatial{128,128};
    gpg::BitArray2D mask{128,128};
    HeightMap elevation{128,128};
    STIMap ground{elevation};
    BuildOccupancy space{ground,mask,mask,&spatial};
    std::uint8_t region[128*128]{},cost[128*128]{};
    PathGrid r{128,128,{0,0},region},c{128,128,{0,0},cost};
    PathGrids paths;
    CInfluenceMap influence;
    PlatoonNukeTask* task=nullptr;
    explicit Driver(Case t) : cmdr::Native(cmdr::Scenario{4}) {
        rules.t=t;sim.mRules=&rules;
        SetMap(t);
        base.mResources=&local;
        for (auto key:{ECON_ENERGY,ECON_MASS}) local.Credit(t.Local(key),ESKIRMISHRES_Slush,key);
        if (t.Base()) strategy.mBases["INITIAL"]=&base;
        strategy.mFlags["NukesSpotted"]=t.Spotted();
        strategy.mDifficulty=3;
        game.army.mVariable.mUnknown16C=t.Rush()?30:0;
        platoon.mSquads[0]->mClass=SQUADCLASS_Attack;
        game.army.mPlatoons={&platoon};
        if (t.Merge()) {
            peer.mArmy=&game.army;peer.mSim=&sim;
            peer.mController=std::make_unique<RootPlatoonTask>(peer);
            peer.mController->mType=ESKIRMISHPLATOONTASK_Nuke;
            peer.mFlag12F=true;
            game.army.mPlatoons.push_back(&peer);
        }
        for (int j=0;j<4;++j) {
            auto& u=units[j];
            u.mVariable.mUnknown115=!t.Alive(j);
            u.mVariable.mTransform28.position=Vec(t.Start());
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed(j)?~0u:0);
            types[j]->mAI.mGuardScanRadius=t.Range();
            u.mAttacker=t.Missing(j)?nullptr:&attackers[j];
            attackers[j].mUnit=&u;
            auto& silo=silos[j];
            u.mSiloBuild=&silo;silo.mUnit=&u;
            for (int k=0;k<2;++k) {
                weapons[j][k]=std::make_unique<RWeaponBlueprint>("launcher",&catalog);
                auto& bp=*weapons[j][k];
                bp.mNukeWeapon=t.Offensive(j,k);bp.mAntiNukeWeapon=t.Defensive(j,k);
                bp.mAmmo.mEnergyCost=t.Cost(j,k,0);bp.mAmmo.mMassCost=t.Cost(j,k,1);
                auto& gun=attackers[j].mWeapons.emplace_back(std::make_unique<UnitWeapon>());
                gun->mBlueprint=&bp;gun->mEnabled=true;gun->mAttributes.mMaxRadius=t.Range();
                silo.mInfo[k+1]={gun.get(),k?t.Ammo(j):t.AntiAmmo(j),5};
            }
            if (t.Busy(j)) Check(silo.Build(j%2+1));
            if (j) (t.Merge() && j==3?peer:platoon).Assign(u,SQUADCLASS_Attack);
        }
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_Nuke;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonNukeTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(platoon.mFlag12F);Value(Bits(task->mRange));Value(Bits(task->mMissileMass));
    }
    void SetMap(Case t) {
        sim.mMap=&ground;sim.mOccupancy=&space;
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
        for (int i=0;i<16;++i) influence.mCells[i].mObserved[1].mValues[9]=t.Economy(i);
        influence.mCells[0].mObserved[2].mValues[6]=t.Friendly();
        game.army.mRecon=&recon;
        recon.mBlips.emplace(5,&blip);
        auto& enemy=units[4];
        enemy.mArmy=&game.enemy;
        enemy.mVariable.mUnknown115=false;
        enemy.mVariable.mUnknown64=t.Incomplete()?.5f:1.f;
        types[4]->mEconomy.mMassValue=t.StructureMass();
        enemy.mSpatial=std::make_unique<EntitySpatialState>();
        auto p=Vec(t.Target());
        enemy.mVariable.mTransform28.position=p;
        auto& state=*enemy.mSpatial;
        state.entry=std::make_unique<SpatialEntry>(spatial,0x100,&enemy);
        state.bounds={{p.x-1,p.y-1,p.z-1},{p.x+1,p.y+1,p.z+1}};
        state.entry->Update(state.bounds);
        state.collision=std::make_unique<DColPrimSphere>(gpg::Sphere{p,.875f},gpg::Vector3{});
    }
    int Step() {
        int result=task->Execute();
        Value(result);Value(task->mPhase);Value(Bits(task->mMissileMass));
        Value(task->mArmed);Value(task->mLaunchers);
        Value(units[3].mPlatoon==&platoon);
        peer.mFlag12F=false;
        Report();
        return result;
    }
    void Finish() {
        peer.mController.reset();
        Close();
        game.army.mPlatoons.clear();strategy.mBases.clear();
        units[4].mSpatial.reset();
        for (auto& u:units) {u.mAttacker=nullptr;u.mSiloBuild=nullptr;}
        base.mResources=nullptr;
        U digest[4]{};sim.mSync.Final(digest);
        for (auto v:digest) Value(v);
    }
};
} // namespace strikeSilo

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return strikeSilo::Cases<strikeSilo::Driver>(argc>1?std::atoi(argv[1]):1024);
}
