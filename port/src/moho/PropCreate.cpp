#include "PropCreate.h"
#include "BuildOccupancy.h"
#include "EntityDB.h"
#include "EntityMesh.h"
#include "EntityRuntime.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "InstanceCounter.h"
#include "NavigationGoal.h"
#include "ProjectileBlueprint.h"
#include "Prop.h"
#include "Sim.h"
#include "STIMap.h"
#include "SimSpawn.h"
#include "StructureObstacle.h"
#include "UnitContacts.h"
#include "UnitLayer.h"
#include <stdexcept>

namespace Moho {
namespace {
InstanceCounter props{"class Moho::Prop"};
} // namespace

int ActivePropInstances() { return props.Update(0); }

Prop::Prop(Sim& sim) : Entity(sim,0x200),mCounted(true) {                      // 0x806e80
    props.Update(1);
}

// The serialized handle identifies membership only. The new database
// reconstructs its heap in entity ID order (0x876df9..0x876e87).
bool Prop::OwnsBoundedHandle() const {
    if (mBoundedHandle<0 || !mSim || !mSim->mEntities) return false;
    auto& db=*mSim->mEntities;
    auto handle=static_cast<unsigned>(mBoundedHandle);
    if (handle>=db.mIndices.size()) return false;
    auto row=static_cast<unsigned>(db.mIndices[handle]);
    return row<db.mHeap.size() && db.mHeap[row].handle==mBoundedHandle &&
           db.mHeap[row].entity.Get()==this;
}

void Prop::RestoreBoundedHandle() {
    if (mBoundedHandle==-1 || OwnsBoundedHandle()) return;
    if (!mSim || !mSim->mEntities) throw std::logic_error("missing bounded prop database");
    mBoundedHandle=mSim->mEntities->QueueBoundedProp(*this);
}

Prop* CreatePropAtCell(Sim& sim,RPropBlueprint* bp,SOCellPos cell) {
    if (!sim.mMap) throw std::logic_error("prop placement requires a map");
    float x=float(cell.x)+.5f,z=float(cell.z)+.5f;
    VTransform pose{{1,0,0,0},{x,sim.mMap->SurfaceHeight(x,z),z}};
    return CreateProp(sim,bp,pose,1,true);
}

Prop* CreatePropAtCell(Sim& sim,const char* name,SOCellPos cell) {
    if (!sim.mRules) throw std::logic_error("prop lookup requires game rules");
    return CreatePropAtCell(sim,sim.mRules->FindProp(RResId(name)),cell);
}

Prop* CreateProp(Sim& sim,const char* name,const VTransform& pose,float scale,bool flag,SimArmy* army) {
    if (!sim.mRules) throw std::logic_error("prop lookup requires game rules");
    return CreateProp(sim,sim.mRules->FindProp(RResId(name)),pose,scale,flag,army);
}

Prop* CreateProp(Sim& sim,RPropBlueprint* bp,const VTransform& pose,float scale,bool flag,SimArmy* army) {
    if (!bp) return nullptr;
    if (!sim.mSpawn || !sim.mEntities || !sim.mMap || !sim.mOccupancy || !sim.mRules)
        throw std::logic_error("prop creation requires a live simulation and map");
    auto& db=*sim.mEntities;
    auto id=db.Allocate(0x2ff00000u);
    std::unique_ptr<Prop> active;
    try {
        active=std::make_unique<Prop>(sim,*bp,id,0x200);                       // 0x806f50
    } catch (...) {
        // Entity releases a bound ID during unwinding. Before Bind only the
        // reservation exists, with a null address in the prop range.
        for (auto& entry:db.ArmyRange(0x2ff))
            if (entry.first==id.value && !entry.second) { db.Release(id);break; }
        throw;
    }
    auto& prop=*active;
    props.Update(1);
    prop.mCounted=true;
    prop.mArmy=army;
    auto size=bp->mDisplay.mUniformScale*scale;
    prop.mVariable.mUnknown0C={size,size,size};
    prop.mPendingCoords=VTransform::Load(pose);
    ChangeEntityLayer(prop,ResolveEntityLayer(prop,pose.position,LAYER_Land));
    prop.ApplyPending();
    prop.ApplyPending();
    prop.mVariable.mUnknown1C[0]=bp->mDefense.mHealth;
    prop.mReclaimMass=bp->mEconomy.mMassValue;
    prop.mReclaimEnergy=bp->mEconomy.mEnergyValue;
    prop.mReclaimTime=bp->mEconomy.mReclaimTime;
    prop.mUnknown244=VIZMODE_Always;
    prop.mVariable.mVisibility=VIZMODE_Always;
    prop.mVariable.mUnknown118=true;
    SetEntityMesh(prop,bp->mDisplay.mMeshBlueprint,nullptr,true,1);
    CallEntityMethod(prop,"OnCreate");
    if (bp->mPhysics.mBlockPath) {
        auto origin=FootprintCell(bp->mFootprint,pose.position);
        sim.mOccupancy->MarkFootprint(bp->mFootprint,origin,true);
        prop.mFootprintMarked=true;
        prop.mObstacleInstalled=ApplyStructureObstacle(sim,*bp,origin);
    }
    if (bp->mPhysics.mDestructable) {
        auto* contacts=sim.mOccupancy->contacts;
        if (!contacts) throw std::logic_error("destructible props require a contact index");
        contacts->Attach(prop);
    }
    prop.mConstant.mUnknown0C=flag;
    return sim.mSpawn->Adopt(std::move(active))->AsProp();
}

Prop::~Prop() {                                                              // 0x807260
    // A partially loaded shell may still hold a handle from the old heap.
    if (OwnsBoundedHandle()) mSim->mEntities->RemoveBoundedProp(mBoundedHandle);
    if (!mCounted) return;
    auto& view=*mSim->mOccupancy;
    if (mFootprintMarked) {
        auto& footprint=GetPropBlueprint()->mFootprint;
        auto cell=FootprintCell(footprint,mVariable.mTransform28.position);
        view.MarkFootprint(footprint,cell,false);
        if (mObstacleInstalled) RemoveStructureObstacle(*mSim,cell);
    }
    if (view.contacts) view.contacts->Detach(*this);
    props.Update(-1);
}
} // namespace Moho
