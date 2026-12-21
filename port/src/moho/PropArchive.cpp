#include "PropArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "BuildOccupancy.h"
#include "EntityArchive.h"
#include "EntityDB.h"
#include "NavigationGoal.h"
#include "ProjectileBlueprint.h"
#include "Prop.h"
#include "Sim.h"
#include "SimReflect.h"
#include "StructureObstacle.h"
#include "UnitContacts.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class Archive> void Priority(Archive* a,void* p,int,RRef*) {          // 0x806d90, 0x806dc0
    auto& info=*static_cast<SPropPriorityInfo*>(p);
    Value(*a,info.priority);
    Value(*a,info.tick);
}

void SaveArgs(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) { // 0x8078a0
    RRef owner{};
    WriteSim(*a,static_cast<Prop*>(p)->mSim,&owner);
    result->mState=kTrackUnowned;
}

void Construct(ReadArchive* a,int,RRef*,SerConstructResult* out) {             // 0x807a50
    RRef owner{};
    Sim* sim=nullptr;
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("Prop archive requires a simulation");
    out->SetUnowned(REF_MakeDynamic(new Prop(*sim)),0);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {            // 0x8084e0, 0x808690
    auto& prop=*static_cast<Prop*>(p);
    Field<Entity>(*a,prop);
    Value(*a,prop.mReclaimMass);
    Value(*a,prop.mReclaimEnergy);
    bool marked=prop.mFootprintMarked;
    Value(*a,marked);
    Value(*a,prop.mKilled);
    SPropPriorityInfo priority{prop.mPriority,prop.mPriorityTick};
    Field(*a,priority);
    Value(*a,prop.mBoundedHandle);
    Value(*a,prop.mReclaimTime);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        prop.mPriority=priority.priority;
        prop.mPriorityTick=priority.tick;
        auto* bp=dynamic_cast<RPropBlueprint*>(prop.mConstant.mBlueprint);
        if (!bp) throw std::runtime_error("missing prop blueprint in archive");
        prop.mFootprintMarked=marked;
        prop.mObstacleInstalled=false;
        auto& sim=*prop.mSim;
        auto& view=*sim.mOccupancy;
        if (bp->mPhysics.mBlockPath) {
            auto origin=FootprintCell(bp->mFootprint,prop.mVariable.mTransform28.position);
            view.MarkFootprint(bp->mFootprint,origin,true);
            prop.mFootprintMarked=true;
            prop.mObstacleInstalled=ApplyStructureObstacle(sim,*bp,origin);
        }
        if (bp->mPhysics.mDestructable) {
            if (!view.contacts) throw std::logic_error("destructible prop requires a contact index");
            view.contacts->Attach(prop);
        }
    }
}
} // namespace

void PROP_RegisterArchive() {
    ENTITY_RegisterArchive();
    PROJECTILE_RegisterReflection();
    Prop::RegisterReflection();
    static BlueprintType<SPropPriorityInfo> type(                              // 0x806c60
        "SPropPriorityInfo",".?AUSPropPriorityInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SPropPriorityInfo> info(Priority<ReadArchive>,Priority<WriteArchive>);
    static SerSaveConstructHelper<Prop> save(SaveArgs);
    static SerConstructHelper<Prop> create(Construct,[](void* p){ delete static_cast<Prop*>(p); });
    static SerSaveLoadHelper<Prop> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
