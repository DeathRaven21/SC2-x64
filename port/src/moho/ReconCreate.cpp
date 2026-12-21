#include "AiReconDB.h"
#include "ReconBlip.h"
#include "DrawMath.h"
#include "DynamicLightPool.h"
#include "EntityDB.h"
#include "EntityRuntime.h"
#include "EntitySpatial.h"
#include "InstanceCounter.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "RandomStream.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimSpawn.h"
#include "UnitBlueprint.h"
#include "UnitInitialization.h"
#include "UnitLifecycle.h"
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter instances{"class Moho::ReconBlip"};                             // 0x682610

EntId Allocate(Sim& sim,const Unit& source) {
    if (!sim.mEntities || !source.mArmy)
        throw std::logic_error("recon contact requires an entity database and source army");
    return sim.mEntities->Allocate((0x300u|source.mArmy->mConstant.mIndex)<<20);
}

gpg::Vector3 FakeOffset(CRandomStream& random,const RUnitBlueprint& bp) {
    const auto& range=bp.mIntel.mJamRadius;
    float radius=float(int(random.mTwister.Integer(range.mMin,range.mMax)));
    float z=float(random.Gaussian());
    float x=float(random.Gaussian());
    radius*=float(random.mTwister.Unit());
    return draw::Unit({x,0,z})*radius;
}

void RemoveSourceLink(ReconBlip& blip) {
    auto* unit=blip.mSource.Get();
    if (!unit || !unit->mLifecycle) return;
    auto& links=unit->mLifecycle->mReconBlips;
    for (auto i=links.size();i>0;--i)
        if (links[i-1]==&blip) links.EraseRange(links.begin()+i-1,links.begin()+i);
}
} // namespace

ReconBlip::ReconBlip(Sim& sim) : Entity(sim,0x100) {                            // 0x67b6f0
    InitializeUnitConstants(mUnitConstant);
    instances.Update(1);
    mCounted=true;
}

ReconBlip::ReconBlip(Sim& sim,Unit& source,bool fake)                           // 0x67afd0
    : Entity(sim,Allocate(sim,source),0x100),mSource(&source),mSourceMobile(source.HasUnitMotion()) {
    InitializeUnitConstants(mUnitConstant);
    mUnknown1A0=true;
    instances.Update(1);
    try {
        if (!sim.mLua) throw std::logic_error("recon contact requires a script state");
        auto imported=LuaImport(sim.mLua,"/lua/sim/Blip.lua");
        if (imported.Push()) {
            LuaObject module(sim.mLua,-1);
            lua_pop(sim.mLua,1);
            Initialize(LuaRawField(module,"Blip"));
        }
        if (auto* actor=source.mActor.get()) {
            mUnitVariable.mPoses[0]=actor->mPrevious;
            mUnitVariable.mPoses[1]=actor->mPose;
        }
        auto* bp=source.GetUnitBlueprint();
        if (fake) {
            if (!bp || !sim.mRandom)
                throw std::logic_error("jammer contact requires a blueprint and random stream");
            mOffset=FakeOffset(*sim.mRandom,*bp);
        } else {
            mVariable.mScmResource=source.mVariable.mScmResource;              // 0x67a730
            mVariable.mMesh=source.mVariable.mMesh;
        }
        mConstant.mBlueprint=bp;
        mVariable.mLayer=source.mVariable.mLayer;
        mUnitConstant.mUnknown0C=fake;
        mPerArmy.resize(sim.mArmies.size());
        if (source.mSpatial) {
            auto& lights=mSpatial->lights;
            lights=source.mSpatial->lights;
            sim.mNewLights.reserve(sim.mNewLights.size()+lights.size());
            for (auto& light:lights) {
                light.id=DynamicLightPool::Get().Allocate();
                light.entity=mConstant.mEntity;
                AppendDynamicLight(sim.mNewLights,light);                          // 0x68cb60
            }
        }
        SyncFromSource();
        mCounted=true;
    } catch (...) {
        instances.Update(-1);
        throw;
    }
}

ReconBlip::~ReconBlip() {                                                     // 0x67b610
    RemoveSourceLink(*this);
    if (mCounted) instances.Update(-1);
}

int ReconBlip::InstanceCount() { return instances.Update(0); }

void ReconBlip::CheckForRemoval() {                                           // 0x67c1c0
    auto* unit=mSource.Get();
    if (unit && !unit->IsDead() && !unit->IsDestroyed() && !IsFake()) return;
    for (const auto& info:mPerArmy) if (info.mVisible) return;
    RemoveSourceLink(*this);
    MarkDestroyed(*this);
}

ReconBlip& CAiReconDBImpl::Acquire(Unit& unit,bool fake) {                      // 0x67d680
    auto viewer=mArmy->mConstant.mIndex;
    auto& links=unit.EnsureLifecycle().mReconBlips;
    for (auto* blip:links) {
        auto& info=blip->mPerArmy.at(viewer);
        if (!info.mVisible && blip->IsFake()==fake) {
            info.mVisible=true;
            return *blip;
        }
    }
    if (!mSim || !mSim->mSpawn) throw std::logic_error("missing recon spawn service");
    auto created=std::make_unique<ReconBlip>(*mSim,unit,fake);
    auto* result=created.get();
    result->mPerArmy.at(viewer).mVisible=true;
    links.InsertRange(links.end(),&result,&result+1);
    mSim->mSpawn->Adopt(std::move(created));
    return *result;
}
} // namespace Moho
