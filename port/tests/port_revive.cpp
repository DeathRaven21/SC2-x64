#include "revive_fixture.h"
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

#include "../src/moho/AnimTree.h"
namespace revive {
using namespace Moho;
struct Rules : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    U mask=0;
    EntityCategory category,empty;
    const EntityCategory& LookupCategory(const char* name) const override {
        return mask>>Key(name)&1?category:empty;
    }
};
struct Army : SimArmy {
    CAiBrain brain;
    CTaskStage stages[6];
    Army() { for (U i=0;i<6;++i) brain.mTaskStages[i]=stages+i; }
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { std::abort(); }
};
struct Native : CommandTaskActions {
    ScriptState vm;
    lua_State* L=vm.Get();
    Rules rules;
    RUnitBlueprint bp{"unit",&rules};
    RWeaponBlueprint weapon{"dummy",&rules};
    std::unique_ptr<RWeaponBlueprint> active[3];
    Army army;
    CAnimTree animation;
    HeightMap heights{16,16};
    STIMap map{heights};
    SpatialDB spatial{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy occupancy{map,mask,mask,&spatial};
    Sim sim;
    EntityDB db;
    unsigned char cells[256]{};
    PathGrid grid{16,16,{},cells};
    PathGrids paths;
    Native() {
        CScriptObject::Register(L);Check(!vm.Run(addweapon::setup,"@weapon"));Check(!vm.Run(script,"@revive"));
        for (auto& w:active) {
            w=std::make_unique<RWeaponBlueprint>("weapon",&rules);
            w->mFireTargetLayerCaps.mLayers[LAYER_Land]=LAYER_Land;
            w->mHeadingArcRange=180;w->mMaxRadius=8;w->mMaxHeightDiff=50;
        }
        rules.category.mSet.Add(0);
        for (U i=0;i<17*17;++i) heights.Data()[i]=std::uint16_t(i*5);
        map.SetWater(true,9);
        paths.costs.resize(6,&grid);paths.regions.resize(6,&grid);
        sim.mLua=L;sim.mArmies={&army};sim.mPathGrids=&paths;sim.mOccupancy=&occupancy;
        sim.mMap=&map;sim.mEntities=&db;sim.mRules=&rules;sim.mCommandActions=this;
        bp.mSizeX=2;bp.mSizeY=3;bp.mSizeZ=4;
        bp.mAverageDensity=bp.mFallingDensity=bp.mInertiaTensorX=bp.mInertiaTensorY=bp.mInertiaTensorZ=1;
        bp.mPhysics.mFuelUseTime=40;bp.mNavigation.mRadius=.5f;
        bp.mNavigation.mFootprintSizeX=1;bp.mNavigation.mDisableOnKilled=true;
        bp.mTransport.mStorageSlots=7;weapon.mDummyWeapon=true;
    }
    bool CostumeAnimation(CAnimTree& anim,const char* name,int slot,const char* kind,int layer) override {
        Check(&anim==&animation && !std::strcmp(name,"Resurrection") && slot==-1 && !kind && layer==-1);
        Show(0xf1);return true;
    }
    void Trace(Unit& u) {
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
    void Test(const Sample& d) {
        NavigationManager manager;
        sim.mGroupPlanner=&manager;
        {
            Unit u(sim,db.Allocate(0),0x800);
            lua_getglobal(L,"actor");Check(u.CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
            rules.mask=d.mask;u.mConstant.mBlueprint=&bp;
            u.mVariable.mUnknown1C[0]=0;u.mVariable.mUnknown1C[1]=128;
            u.mVariable.mLayer=ELayer(d.layer);
            u.mVariable.mTransform28={{1,0,0,0},{5,6,7}};
            u.mUnitVariable.mUnknown2C[0]=.75f;u.mUnitVariable.mUnknown2C[3]=.5f;
            u.GetAttributes().mValues[1]=-4;
            u.mUnitVariable.mMovement=RULEUMT_Land;u.mUnitVariable.mPathMove=PMT_Invalid;
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.carrier?0x100:0);
            u.mUnitAnimation=d.animation?&animation:nullptr;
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
            if (!d.count && d.dummy) {
                InstallUnitWeapons(u,false);
                Check(!u.mAttacker && !u.mUnitConstant.mUnknown00);
            }
            if (d.prior) {
                InstallUnitMotion(u,bp.mPhysics.mMotionType);
                u.CleanupAfterDeath();
            }
            if (d.queues) InstallUnitQueues(u);
            u.mVariable.mUnknown115=d.dead;u.mVariable.mUnknown116=false;
            u.mUnknown9B1=true;u.mUnknown1A1=d.destroyed;
            Resurrect(u,d.self?&u:nullptr,"test",d.fraction);
            Trace(u);
            u.CleanupAfterDeath();
            Trace(u);
        }
        Check(db.mEntitySets.Empty() && sim.mDirty.Empty());
        sim.mStage958.Tick();sim.mTaskStage.Tick();
        for (auto& stage:army.stages) stage.Tick();
        sim.mGroupPlanner=nullptr;
        Check(!lua_gettop(L));lua_getglobal(L,"result");std::puts(lua_tostring(L,-1));
        lua_settop(L,0);Check(!vm.Run("result=''","@reset"));
    }
};
} // namespace revive
int main(int argc,char** argv) { return revive::Cases<revive::Native>(argc,argv); }
