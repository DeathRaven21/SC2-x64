#include "Entity.h"
#include "BuildOccupancy.h"
#include "EntityBlueprint.h"
#include "EntityClass.h"
#include "EntityDB.h"
#include "EntitySpatial.h"
#include <stdexcept>

namespace Moho {
namespace {
void AddEntry(Entity& entity,Sim& sim,unsigned flags) {
    auto* map=sim.mOccupancy;
    if (!map || !map->db)
        throw std::logic_error("entity construction requires a spatial database");
    auto state=std::make_unique<EntitySpatialState>();
    state->entry=std::make_unique<SpatialEntry>(*map->db,flags,&entity);
    entity.mSpatial=std::move(state);
}
} // namespace

Entity::Entity(Sim& sim,unsigned flags) : Entity(&sim) {                      // 0x75d460, archive shell
    AddEntry(*this,sim,flags);
    mPendingScale=0;
    mLastTick=0;
    mUnknown240=2;
    mDirty.MoveToTailOf(&sim.mDirty);
}

Entity::Entity(Sim& sim,EntId id,unsigned flags) : Entity(&sim) {             // 0x75dc80
    AddEntry(*this,sim,flags);
    Activate(id);
}

Entity::Entity(Sim& sim,const LuaObject& table,EntId id)
    : Entity(sim,id,0x800) {                                                  // 0x75da30
    CScriptObject::Attach(table);
}

Entity::Entity(Sim& sim,REntityBlueprint& bp,EntId id,unsigned flags)
    : Entity(sim,EntityPrototype(sim.mLua,bp)) {                              // 0x75d750
    AddEntry(*this,sim,flags);
    mConstant.mBlueprint=&bp;
    Activate(id);
}

void Entity::Activate(EntId id) {                                             // 0x75dec0
    auto& sim=*mSim;
    if (!sim.mEntities) throw std::logic_error("missing entity database");
    unsigned army=(id.value>>20)&0xff;
    mArmy=army!=0xff && army<sim.mArmies.size() ? sim.mArmies[army] : nullptr;
    mConstant.mEntity=id;
    mConstant.mUnknown08=unsigned(sim.mTick);
    mUnknown238=mUnknown23C=mUnknown244=2;
    mUnknown240=4;
    mVariable.mUnknown115=false;
    mVariable.mLayer=LAYER_None;
    mPendingScale=1;
    mLastTick=0;
    mUnknown1A0=mUnknown1A1=mUnknown1A2=mUnknown1A3=false;
    mTrackWeaponStats=false;
    sim.mEntities->Bind(id,*this);
    mRegistered=true;
    sim.mStage958.NewThread(this,false);
    ResetCollision();
    auto* bp=mConstant.mBlueprint;
    mUnknown1D8=bp ? bp->mCollisionTestType : COLLISIONTEST_None;
    mUnknown2B4=true;
    mDirty.MoveToTailOf(&sim.mDirty);
    if (bp) {
        mStatsName=bp->mBlueprintId.c_str();
        if (!bp->mDescription.empty())
            mStatsName+="("+std::string(bp->mDescription.c_str())+")";
        mStatsName+="-"+std::to_string(id.value&0xffff);
    } else mStatsName.clear();
}

void Entity::ResetCollision() {                                               // 0x761b90
    auto* bp=mConstant.mBlueprint;
    if (!bp || bp->mCollisionShape==COLSHAPE_None) {                           // 0x761b60
        SetEntityCollision(*this,nullptr);
        return;
    }
    if (bp->mCollisionShape==COLSHAPE_Box) {                                 // 0x761990
        auto half=gpg::Vector3{bp->mSizeX*.5f,bp->mSizeY*.5f,bp->mSizeZ*.5f};
        gpg::Vector3 center{bp->mCollisionOffsetX,bp->mCollisionOffsetY+half.y,bp->mCollisionOffsetZ};
        draw::Box3f box{center,{{1,0,0},{0,1,0},{0,0,1}},half};
        SetEntityCollision(*this,std::make_unique<DColPrimBox>(box,center));
    } else if (bp->mCollisionShape==COLSHAPE_Sphere) {                       // 0x761a90
        float radius=bp->mSizeX*.5f;
        gpg::Vector3 center{bp->mCollisionOffsetX,bp->mCollisionOffsetY+radius,bp->mCollisionOffsetZ};
        SetEntityCollision(*this,std::make_unique<DColPrimSphere>(gpg::Sphere{center,radius},center));
    }
}

void SetEntityCollision(Entity& e,std::unique_ptr<CColPrimitiveBase> shape) {
    if (!e.mSpatial) e.mSpatial=std::make_unique<EntitySpatialState>();
    auto& spatial=*e.mSpatial;
    spatial.collision=std::move(shape);
    // Initial enrollment uses the shape's own bounds. The unit skirt
    // adjustment is only applied by the later Unit pose update.
    if (spatial.collision) spatial.collision->SetPose(e.mVariable.mTransform28);
    if (spatial.entry) spatial.entry->Update(spatial.collision.get());
    e.RefreshBounds();
}
} // namespace Moho
