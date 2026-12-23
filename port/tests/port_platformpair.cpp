#include "platformpair_fixture.h"
#include "../src/moho/EntityAttach.h"
#include "../src/moho/UnitAttachment.h"
#include "../src/moho/RaisedPlatformIndex.h"
#include "../src/moho/UnitArchive.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCreate.h"
#include "../src/moho/UnitInitialization.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Archive.h"
extern "C" {
#include <lua.h>
}
#include "../src/moho/SimArmy.h"
#include "../src/moho/NavigationManager.h"
#include "../src/moho/UnitNavigation.h"

namespace platformpair {
using namespace Moho;
using namespace gpg;
struct Army final : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    ScriptState vm;
    Army army;
    NavigationManager planner;
    RaisedPlatformIndex decks;
    SpatialDB grid{32,32};
    STIMap terrain{768,768};
    BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"test-unit",&spec};
    Native() {
        UNIT_RegisterArchive();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Army),RTYPE_Of<SimArmy>());
        auto& paths=planner.Paths();
        for (int layer:{0,1})
            std::memset(paths.CreateCosts(EPathMoveType(layer),768,768),1,768*768);
        paths.InitializeSolvers();
        terrain.FillHeights({0,0,768,768},base);
        map.platforms=&decks;
        sim.mMap=&terrain;
        sim.mOccupancy=&map;
        sim.mGroupPlanner=&planner;
        sim.mPathGrids=&paths.Grids();
        army.mVariable.mPersonality="ai";
        army.mConstant.mIndex=1;
        bp.mSizeX=bp.mSizeZ=1;
        bp.mNavigation.mRadius=1.8f;
        bp.mNavigation.mRepulseRange=1.5f;
        bp.mNavigation.mMaxRepulseForce=3.f;
        bp.mPhysics.mMaxSpeed=4;
        bp.mPhysics.mRotateOnSpot=false;
        bp.mPhysics.mTurnRate=270;
        bp.mPhysics.mMaxAcceleration=10;
        bp.mPhysics.mMaxBrake=10;
    }
    using Ptr=std::unique_ptr<Unit>;
    Ptr Make(bool product,const Case& d) {
        auto p=std::make_unique<Unit>(sim,0x100);
        auto& u=*p;
        CountUnitInstance(u);
        InitializeUnitConstants(u.mUnitConstant);
        u.mConstant.mEntity={product?productId:factoryId};
        u.mConstant.mBlueprint=&bp;
        u.mArmy=&army;
        u.mUnknown1D8=0;
        u.mVariable.mLayer=LAYER_Land;
        u.mUnitVariable.mMovement=RULEUMT_Land;
        u.mVariable.mTransform28={{1,0,0,0},{d.x,product?124.633255f:base,product?d.z:479.f}};
        auto& life=u.EnsureLifecycle();
        if (product) {
            life.mUnitMotion=std::make_unique<CUnitMotion>();
            u.mUnitMotion=life.mUnitMotion.get();
            u.mUnitMotion->mUnit=&u;
            u.mUnitMotion->mUnknown90=true;
            if (d.attachedMotion) {
                u.mUnitMotion->mState=MotionState::Attached;
                u.mUnitVariable.mUnknown20|=1LL<<UNITSTATE_Attached;
            }
        }
        return p;
    }
    void Save(FILE* file,U i) {
        Case d(i);
        bp.mPhysics.mRaisedPlatforms.assign(deck,deck+(d.withPlatform?12:0));
        Check(!ActiveUnitInstances());
        Ptr pair[]{Make(false,d),Make(true,d)};
        auto& factory=*pair[0];
        auto& product=*pair[1];
        factory.mAttachedEntities.emplace_back(&product);
        product.mParent.Set(&factory);
        if (d.hadLink) product.mUnitMotion->mRaisedPlatform.Set(&factory);
        {
            BinaryWriteArchive out(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            out.PreRegisterOwned(REF_MakeDynamic(&sim));
            out.PreRegisterOwned(REF_MakeDynamic(&bp));
            out.PreRegisterOwned(REF_MakeDynamic<SimArmy>(&army));
            for (U j=0;j<2;++j) {
                RRef owner{};
                out.WritePointer(REF_MakeDynamic(pair[d.Root(j)].get()),kTrackOwned,&owner);
            }
        }
        Check(DetachEntity(product,factory));
        for (U j:{1u,0u}) {
            pair[j]->mArmy=nullptr;
            pair[j].reset();
        }
    }
    void Load(FILE* file,U i) {
        Case d(i);
        Check(!ActiveUnitInstances());
        Ptr pair[2];
        {
            BinaryReadArchive in(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            in.PreRegister(REF_MakeDynamic(&sim));
            in.PreRegister(REF_MakeDynamic(&bp));
            in.PreRegister(REF_MakeDynamic<SimArmy>(&army));
            for (U j=0;j<2;++j) {
                RRef owner{};
                auto* info=in.ReadPointer(&owner);
                Check(info && info->mObj && info->mType==RTYPE_Of<Unit>());
                info->mState=kTrackOwned;
                pair[d.Root(j)].reset(static_cast<Unit*>(info->mObj));
            }
        }
        auto& factory=*pair[0];
        auto& product=*pair[1];
        Check(factory.GetId().value==factoryId && product.GetId().value==productId);
        Check(!factory.mUnitMotion && product.mUnitMotion && product.mNavigationAgent);
        Check(product.mNavigationAgent->mCosts);
        auto& m=*product.mUnitMotion;
        Check(product.mParent.Get()==&factory && factory.mAttachedEntities.size()==1 &&
              factory.mAttachedEntities.front().Get()==&product);
        Check(bool(factory.mRaisedPlatformData)==d.withPlatform);
        auto linked=[&] {
            auto* owner=m.mRaisedPlatform.Get();
            Check(!owner || owner==&factory);
            return owner!=nullptr;
        };
        Check((m.mState==MotionState::Attached)==d.attachedMotion);
        Check(product.HasState(UNITSTATE_Attached)==d.attachedMotion);
        Check(!vm.Run(observer,"@fixture"));
        auto* L=vm.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"product");
        Check(product.CScriptObject::Attach(LuaObject(L,-1)));
        // The first LuaRefMetatable lookup can leave its registry miss.
        // Restore the stack before the motion callback, as script_task does.
        Check(lua_istable(L,1) && lua_gettop(L)<=2);
        lua_settop(L,0);
        bool prior=linked();
        Check(DetachUnit(product,factory,true,false));
        Check(!product.mParent.Get() && m.mState==MotionState::None && !product.HasState(UNITSTATE_Attached));
        Check(!vm.Run(VerifyEvent(d.attachedMotion),"@fixture") && !lua_gettop(L));
        bool detached=linked();
        VTransform pose{{1,0,0,0},{d.x,124.633255f,d.z}};
        m.ConformToTerrain(pose);
        Report(i,prior,detached,pose.position.y,linked());
        UnregisterUnitNavigation(product);
        for (U j:{1u,0u}) {
            pair[j]->mArmy=nullptr;
            pair[j].reset();
        }
    }
};
} // namespace platformpair
int main(int argc,char** argv) {
    return entityser::Run<platformpair::Native>(argc>1?std::atoi(argv[1]):32);
}
