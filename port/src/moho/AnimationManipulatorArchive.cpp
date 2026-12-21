#include "AnimationManipulator.h"
#include "AniActorReflect.h"
#include "AnimBlueprint.h"
#include "ArchiveFields.h"
#include "ScaResource.h"
#include "Unit.h"
#include "UnitReferences.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/RVectorType.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {           // 0x716d50
    result->SetUnowned(REF_MakeDynamic(new CAnimationManipulator),0);
}

// 0x71b790, 0x71b960. The actor owns the manipulator. The animation clip
// may also be held by pose controls. The display name and the temporary
// list of fading controls are absent from the record.
template<class A> void Fields(A* a,void* p,int,RRef*) {
    auto& m=*static_cast<CAnimationManipulator*>(p);
    Field<IAniManipulator>(*a,m);
    Field<WeakPtr<Unit>>(*a,m.mUnit);
    Field(*a,m.mBoneMask);
    RRef owner{};
    if constexpr (std::is_same_v<A,ReadArchive>) SER_ReadShared(*a,m.mAnimation,&owner);
    else SER_WriteShared(*a,m.mAnimation,&owner);
    Value(*a,m.mRate);
    Value(*a,m.mTime);
    Value(*a,m.mFrame);
    Value(*a,m.mLooping);
    Value(*a,m.mFrameChanged);
    Value(*a,m.mPaused);
    Value(*a,m.mFlagCB);
    Value(*a,m.mFlagCC);
    Value(*a,m.mByDirection);
    Value(*a,m.mBySpeed);
    Value(*a,m.mNextEvent);
    Value(*a,m.mSerial);
    Value(*a,m.mControlId);
    Value(*a,m.mPreviousTime);
    Value(*a,m.mEnded);
    auto* events=const_cast<RAnimEventsBlueprint*>(m.mEvents);
    TransferUnowned(*a,events);                                              // 0x71bd20, 0x71bd80
    if constexpr (std::is_same_v<A,ReadArchive>) m.mEvents=events;
}
} // namespace

void ANIMATOR_RegisterArchive() {
    ANIACTOR_RegisterReflection();
    ANIM_RegisterReflection();
    UNIT_RegisterReferences();
    RTYPE_RegisterBoolVector();
    static SerConstructHelper<CAnimationManipulator> create(
        Construct,[](void* p){delete static_cast<CAnimationManipulator*>(p);});
    static SerSaveLoadHelper<CAnimationManipulator> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
