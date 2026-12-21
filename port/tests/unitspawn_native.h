#pragma once
#include "entity_class_world.h"
#undef Check
#include "unitspawn_fixture.h"
#include "../src/moho/RandomStream.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/UnitAnimation.h"
#include "../src/moho/CostumeBlueprint.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/UnitNavigation.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/SimSpawn.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandTaskActions.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitComponents.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"
extern "C" {
#include <lua.h>
}

namespace unitspawn {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    U mask=0;
    EntityCategory category,empty;
    const EntityCategory* aircraft=nullptr;
    RMeshBlueprint mesh{"decor",this};
    REntityCostumeBlueprint costumes[3]{{"abc",this},{"bc",this},{"c",this}};
    REntityCostumeSetBlueprint sets[2]{{"set",this},{"other",this}};
    RMeshBlueprint* FindMesh(const RResId& key) override {
        return key.mName=="decor"?&mesh:nullptr;
    }
    REntityCostumeBlueprint* FindCostume(const RResId& key) override {
        return &costumes[key.mName.at(0)-'a'];
    }
    REntityCostumeSetBlueprint* FindCostumeSet(const RResId& key) override {
        Check(key.mName=="set");return &sets[0];
    }
    Rules() {
        for (U i=0;i<3;++i) {
            auto& item=costumes[i];
            item.mEntityMesh=i==0?"base":"";
            sets[i==2].mCostumes.emplace_back().mCostumeName=&"abc"[i];
            item.mCostumeCategories.push_back(i==0?"body":i==1?"head":"arms");
            item.mOrnaments.push_back({i==1?"-2":"root","decor",.5f+i,
                {-2.f-i,.125f,8.f},.5f*i,-.125f,.75f});
            item.mOrnaments.push_back({"root","unknown",1,{}});
        }
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        if (aircraft && !std::strcmp(name,"AIR")) return *aircraft;
        return mask>>Key(name)&1?category:empty;
    }
};
struct Army : SimArmy {
    Sim* sim=nullptr;
    CAiBrain brain;
    CArmyStats stats;
    CAiReconDBImpl recon;
    CEconomy* economy=nullptr;
    CEconomy* GetEconomy() override { return economy; }
    CTaskStage stages[6];
    Army() { for (U i=0;i<6;++i) brain.mTaskStages[i]=stages+i; }
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return &stats; }
};
struct Native : CommandTaskActions {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    RWeaponBlueprint weapon{"dummy",&rules};
    std::unique_ptr<RWeaponBlueprint> active[3];
    Army army;
    HeightMap heights{32,32};
    STIMap map{heights};
    SpatialDB spatial{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy occupancy{map,mask,mask,&spatial};
    Sim sim;
    CRandomStream random{123};
    EntityDB db;
    unsigned char cells[32*32]{};
    PathGrid grid{32,32,{},cells};
    PathGrids paths;
    CInfluenceMap influence;
    SimSpawnService service;
    Native() {
        DISK_SetFileSystem(std::make_unique<entityclass::Files>());
        CScriptObject::Register(L);Check(!vm.Run(addweapon::setup,"@weapon"));Check(!vm.Run(script,"@unitspawn"));
        lua_getglobal(L,"brain");Check(army.brain.Attach(LuaObject(L,-1)));lua_settop(L,0);
        sim.mRandom=&random;
        army.sim=&sim;army.mRecon=&army.recon;army.mUnitSets.resize(1);
        sim.mSpawn=&service;
        bp.mSource="/units/u_unit.bp";bp.mScriptModule="/class.lua";bp.mScriptClass="TypeClass";
        bp.mDefense.mHealth=80;bp.mDefense.mMaxHealth=100;
        bp.mGeneral.mCapCost=0;
        for (auto& w:active) {
            w=std::make_unique<RWeaponBlueprint>("weapon",&rules);
            w->mFireTargetLayerCaps.mLayers[LAYER_Land]=LAYER_Land;
            w->mHeadingArcRange=180;w->mMaxRadius=8;w->mMaxHeightDiff=50;
        }
        rules.category.mSet.Add(0);
        for (U i=0;i<33*33;++i) heights.Data()[i]=std::uint16_t(i*5);
        map.SetWater(false,9);
        paths.costs.resize(6,&grid);paths.regions.resize(6,&grid);
        sim.mLua=L;sim.mArmies={&army};sim.mPathGrids=&paths;sim.mOccupancy=&occupancy;
        sim.mMap=&map;sim.mEntities=&db;sim.mRules=&rules;sim.mCommandActions=this;
        influence=CInfluenceMap(sim,army);Check(influence.mCount==1);
        army.mInfluenceMap=&influence;army.SetUnitCap(64);
        bp.mSizeX=2;bp.mSizeY=3;bp.mSizeZ=4;
        bp.mAverageDensity=bp.mFallingDensity=bp.mInertiaTensorX=bp.mInertiaTensorY=bp.mInertiaTensorZ=1;
        bp.mPhysics.mFuelUseTime=40;bp.mNavigation.mRadius=.5f;
        bp.mNavigation.mFootprintSizeX=1;bp.mNavigation.mDisableOnKilled=true;
        bp.mTransport.mStorageSlots=7;weapon.mDummyWeapon=true;
    }
    void Stats() {
        Show(influence.mLocations.size());
        for (auto* name:stats) {
            auto* item=army.stats.Find(name);
            Show(item?U(item->mValue.load()):0);
            Show(item && !item->mByBlueprint.empty()?Raw(item->mByBlueprint.at(&bp)):0);
        }
    }
    void Trace(Unit& u) {
        Stats();
        Show(u.mVariable.mLayer);Show(u.IsBeingBuilt());Show(Raw(u.mVariable.mUnknown64));
        Show(u.mLifecycle->mEngineer);Show(u.mLifecycle->mNaval);Show(u.mUnknown9AF);Show(u.mLifecycle->mGridBasedMotion);
        U words[7];static_assert(sizeof(VTransform)==sizeof words);
        std::memcpy(words,&u.GetTransform(),sizeof words);
        for (U word:words) Show(word);
        U fields=0;
        for (bool b:{bool(u.mUnitMotion),bool(u.mCommandQueue),bool(u.mAlternateQueue),bool(u.mCommandIL),
                     bool(u.mNavigationAgent),bool(u.mAttacker),bool(u.mDispatch),bool(u.mAlternateDispatch),
                     bool(u.mDispatchIL),bool(u.mNavigator),bool(u.mBuilder),bool(u.mSiloBuild),bool(u.mTransport),
                     bool(u.mBody),bool(u.mSpatial->collision)})
            fields=fields*2+b;
        Show(fields);Show(Raw(u.mVariable.mUnknown1C[0]));Show(U(u.IsDead())+256*u.mVariable.mUnknown116);
        auto& data=u.mUnitVariable;
        Show(Raw(data.mUnknown2C[0]));Show(Raw(data.mUnknown2C[3]));Show(data.mMovement);Show(data.mPathMove);
        Show(u.WeaponCount());Show(u.mUnknown9B2);
        Show(u.GetAttributes().mUnknownA4);Show(u.mUnknown9B1);Show(u.mUnitConstant.mUnknown00);
        if (auto* m=u.mUnitMotion) {
            Show(Raw(m->mFuelUseTime));Show(Raw(m->mSurface));Show(Raw(m->mSurfaceOffset));Show(U(m->mVertical));
        }
        Show(sim.mDirty.mPrev==&u.mDirty);
        Show(sim.mTaskStage.mRunning.Empty());Show(sim.mTaskStage.mWaiting.Empty());
        for (U i:{0,2,3}) {
            auto& stage=army.stages[i];
            Show(stage.mRunning.Empty());Show(stage.mWaiting.Empty());
        }
    }
    void CheckFailures() {
        VTransform transform{{1,0,0,0},{5,6,7}};
        SUnitCreationData data{army,bp,transform,1};
        for (int failure=0;failure<4;++failure) {
            sim.mOccupancy=failure==0?nullptr:&occupancy;
            army.mRecon=failure==1?nullptr:&army.recon;
            sim.mRandom=failure==2?nullptr:&random;
            data.mFlag24=false;
            bp.mDisplay.mSpawnRandomRotation=true;
            bp.mPhysics.mMotionType=ERuleBPUnitMovementType(1);
            if (failure==3) {
                bp.mAnimTree.mAnimTreeStates.resize(1);
                bp.mAnimTree.mAnimTreeStates[0].mParentID=0;
            }
            bool rejected=false;
            try { service.ConstructUnit(data); }
            catch (const std::logic_error&) { rejected=true; }
            Check(rejected && !ActiveUnitInstances() && !service.ActiveCount());
            Check(db.Entries().begin()==db.Entries().end() && db.mEntitySets.Empty() && sim.mDirty.Empty());
            Check(influence.mLocations.empty() && army.mUnitSets[0].mMembers.empty());
            sim.mStage958.Tick();sim.mTaskStage.Tick();
        }
    }
    void Test(const Sample& d) {
        NavigationManager manager;
        sim.mGroupPlanner=&manager;
        {
            auto& tree=bp.mAnimTree;
            tree.mAnimTreeStates.clear();
            if (d.tree) {
                tree.mStartStateID=0;
                tree.mAnimTreeStates.resize(2);
                auto* s=tree.mAnimTreeStates.data();
                s[0].mStateID=0;s[0].mStateName="Idle";s[0].mTransitions.push_back({"Created",1});
                s[1].mStateID=1;s[1].mStateName="Alive";
            }
            auto& costume=bp.mCostume;
            costume.mEnabled=d.costume;
            costume.mDefaultSets.clear();
            costume.mRequiredCostumeCategories.clear();
            if (index&4) costume.mDefaultSets.push_back("set");
            if (index&8) costume.mRequiredCostumeCategories={"body","head","missing"};
            rules.costumes[2].mEntityMesh=index&16?"other":"";
            rules.mask=d.mask;bp.mGeneral.mCommandCaps=ERuleBPUnitCommandCaps(d.carrier?0x100:0);
            bp.mCollisionShape=ECollisionShape(d.shape);
            bp.mPhysics.mMotionType=ERuleBPUnitMovementType(d.type);
            bp.mEconomy.mBuildableCategory.resize(d.build?1:0);
            sim.mSync.Init();
            auto& guns=bp.mResolvedWeapons;
            guns.clear();
            if (d.dummy) guns.push_back(&weapon);
            for (U i=0;i<d.count;++i) {
                auto& w=*active[i];
                w.mInitiallyDisabled=(d.wait>>i)&1;w.mManualFire=(d.manual>>i)&1;w.mIsMelee=false;
                w.mRateOfFire=d.rate;w.mTargetCheckInterval=d.seconds;w.mLabel=char('a'+i);
                guns.push_back(&w);
            }
            if (d.dummy) guns.push_back(&weapon);
            bp.mDisplay.mSpawnRandomRotation=index%5==1;
            bp.mGeneral.mCapCost=d.cap;
            VTransform transform{{0,0,1,0},{d.x,d.y,d.z}};
            SUnitCreationData data{army,bp,transform,int(d.layer),nullptr,d.instant};
            data.mFlag24=d.preserve;
            auto* u=d.service?service.CreateUnit(data):service.ConstructUnit(data);
            Check(u && service.ActiveCount()==1 && db.Find(u->mConstant.mEntity)==u);
            Show(u->GetId().value);
            Trace(*u);
            for (int run=0;run<2;++run) {
                if (run) {
                    if (d.costume && (index&32)) u->mCostumes->Add(rules.sets[1],UCL_Dynamic);
                    u->mSim->mCommandActions->RefreshCostume(*u);
                }
                const auto& ornaments=u->mVariable.mOrnaments;
                Show(ornaments.size());
                for (const auto& item:ornaments) {
                    Check(item.mMesh==&rules.mesh);
                    U bits[7];std::memcpy(bits,&item.mTransform,sizeof bits);
                    for (U value:bits) Show(value);
                    Show(item.mId);Show(item.mBone);Show(Raw(item.mScale));
                }
                auto& state=u->mLifecycle->mAnimation;
                auto* player=state?state->player.Get():nullptr;
                Show(u->mUnitAnimation!=nullptr);Show(player!=nullptr);
                Show(u->mAnimationMap!=nullptr);Show(u->mCostumes!=nullptr);
                if (auto* t=u->mUnitAnimation) {
                    Show(t->mCurrent);Check(t->mPlayer.Get()==player);
                    Show(u->mAnimationMap->mEntries.size());Check(u->mAnimationMap->mOwner==u);
                }
            }
            Unit guard;
            if (index%3==1) guard.SetGuardTarget(u);
            Show(guard.GuardTarget()!=nullptr);
            if (index%4==1) {
                auto* agent=u->mNavigationAgent;
                if (agent) { agent->mUnknownF0=42;agent->mUnknownF2=1; }
                UnregisterUnitNavigation(*u);
                if (agent) {
                    Show(agent->mUnknownF0+65536u*agent->mUnknownF2);
                    Show(agent->mIndex!=nullptr);
                }
            }
            Show(ActiveUnitInstances());
            Show(army.mUnitSets[0].mMembers.size());
            Check(service.Retire(*u));
            db.mDeferred.clear();
            Show(guard.GuardTarget()!=nullptr);
            if (index%3==1) Check(guard.mUnknown9B2);
            Stats();
            Show(ActiveUnitInstances());
            Show(army.mUnitSets[0].mMembers.size());
            Check(!service.ActiveCount());
        }
        Check(db.mEntitySets.Empty() && sim.mDirty.Empty());
        sim.mStage958.Tick();sim.mTaskStage.Tick();
        for (auto& stage:army.stages) stage.Tick();
        sim.mGroupPlanner=nullptr;
        lua_settop(L,0);lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace unitspawn
