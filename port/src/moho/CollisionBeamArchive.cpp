#include "CollisionBeam.h"
#include "AiAttackerImpl.h"
#include "AimManipulatorReflect.h"
#include "AniManipulatorFields.h"
#include "AttackerTaskReflect.h"
#include "EntityArchive.h"
#include "EffectWeak.h"
#include "SimReflect.h"
#include "UnitWeapon.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
void SaveArgs(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* result) {
    RRef owner{};
    WriteSim(*a,static_cast<CollisionBeam*>(p)->mSim,&owner);
    result->mState=kTrackUnowned;
}
void Construct(ReadArchive* a,int,RRef*,SerConstructResult* result) {
    Sim* sim=nullptr;
    RRef owner{};
    ReadSim(*a,sim,&owner);
    if (!sim) throw std::runtime_error("CollisionBeam archive requires a simulation");
    result->SetUnowned(REF_MakeDynamic(new CollisionBeam(*sim)),0);
}
template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {            // 0x75c0b0, 0x75c240
    using namespace ani_fields;
    auto& b=*static_cast<CollisionBeam*>(p);
    Field<Entity>(*a,b);
    Field<ManyToOneBroadcaster<ECollisionBeamEvent>>(*a,b);
    Value(*a,b.mUnknown2D0);
    Value(*a,b.mInterval);
    Value(*a,b.mLength);
    Field<WeakPtr<IEffect>>(*a,b.mEmitter);
    Field<WeakPtr<UnitWeapon>>(*a,b.mWeapon);
    Value(*a,b.mEnabled);
    Value(*a,b.mMonitoring);
    Value(*a,b.mTicks);
    Value(*a,b.mHitsPerCheck);
    Value(*a,b.mSpread);
}
} // namespace

void BEAM_RegisterArchive() {
    ENTITY_RegisterArchive();
    ATTACKER_RegisterTasks();
    AIM_RegisterReflection();
    CollisionBeam::RegisterReflection();
    EFFECT_RegisterWeak();
    static SerSaveConstructHelper<CollisionBeam> save(SaveArgs);
    static SerConstructHelper<CollisionBeam> create(Construct,[](void* p){ delete static_cast<CollisionBeam*>(p); });
    static SerSaveLoadHelper<CollisionBeam> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
