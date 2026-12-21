#include "AniActorReflect.h"
#include "AniActor.h"
#include "AniManipulatorReflect.h"
#include "BuilderArm.h"
#include "BlueprintType.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {
namespace {
using namespace gpg;
void ConstructActor(ReadArchive*,int,RRef*,SerConstructResult* out) {           // 0x712b80, 0x712b90
    out->SetUnowned(REF_MakeDynamic(new CAniActor),0);
}
void DeleteActor(void* p) { delete static_cast<CAniActor*>(p); }                // 0x714760

void SaveActor(WriteArchive* a,void* object,int,RRef*) {                        // 0x715f90
    auto& actor=*static_cast<CAniActor*>(object);
    // The addresses of the two shared_ptr fields have their own IDs,
    // even when the pointed-to poses alias each other.
    a->PreRegisterOwned(REF_MakeDynamic(&actor.mPose));
    a->PreRegisterOwned(REF_MakeDynamic(&actor.mPrevious));
    RRef owner{};
    SER_WriteShared(*a,actor.mPose,&owner);
    owner={};
    SER_WriteShared(*a,actor.mPrevious,&owner);
    auto* head=&actor.mManipulators;
    for (auto* n=head->mNext;n!=head;n=n->mNext) {                            // 0x712cc0
        auto* m=static_cast<IAniManipulator::Link*>(n)->owner;
        owner={};
        a->WritePointer(REF_MakeDynamic(m),kTrackOwned,&owner);
    }
    owner={};
    a->WritePointer(RPointerType<IAniManipulator>::MakeRef(nullptr),kTrackOwned,&owner);
}
void LoadActor(ReadArchive* a,void* object,int,RRef*) {                         // 0x715ef0
    auto& actor=*static_cast<CAniActor*>(object);
    a->PreRegister(REF_MakeDynamic(&actor.mPose));
    a->PreRegister(REF_MakeDynamic(&actor.mPrevious));
    RRef owner{};
    SER_ReadShared(*a,actor.mPose,&owner);
    owner={};
    SER_ReadShared(*a,actor.mPrevious,&owner);
    for (;;) {                                                                 // 0x712d40
        owner={};
        auto* info=a->ReadPointer(&owner);
        if (!info->mObj) return;
        auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<IAniManipulator>());
        auto* m=static_cast<IAniManipulator*>(ref.mObj);
        if (!m) return;
        info->mState=kTrackOwned;
        // Preserve archive order, including equal priorities.
        m->mLink.MoveToTailOf(&actor.mManipulators);
    }
}
} // namespace

void ANIACTOR_RegisterReflection() {
    ANIPOSE_RegisterReflection();
    RTYPE_RegisterSharedPointer<CAniPose>(".?AV?$shared_ptr@VCAniPose@Moho@@@boost@@");
    static BlueprintType<CAniActor> type("CAniActor",".?AVCAniActor@Moho@@",nullptr);
    static SerConstructHelper<CAniActor> construct(ConstructActor,DeleteActor);
    static SerSaveLoadHelper<CAniActor> data(LoadActor,SaveActor);
    ANIMANIP_RegisterReflection();
}
} // namespace Moho
