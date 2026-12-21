#include "PlatoonPlanArchive.h"
#include "AiStrategyArchive.h"
#include "AiSkirmishStrategicManager.h"
#include "ArchiveFields.h"
#include "PlatoonNeuralAir.h"
#include "PlatoonNeuralSurface.h"
#include "SimulationEnums.h"
#include "Unit.h"
#include "gpg/RVectorType.h"

namespace Moho::plan_archive {
namespace {
using namespace gpg;
using namespace archive_fields;

using Air=PlatoonNeuralAirTask;
using Land=PlatoonNeuralLandAttackTask;
using Naval=PlatoonNeuralNavalAttackTask;

// Air 0x8ea710 / 0x8eab70, land 0x8f3630 / 0x8f3a70,
// naval 0x8fad80 / 0x8fb190. The wire order differs from the field order.
// An older archive skips later fields, including on in-place loads.
template<class Plan,class A> void Fields(A* a,void* p,int version,RRef*) {
    constexpr bool land=std::is_same_v<Plan,Land>;
    auto& t=*static_cast<Plan*>(p);
    auto& o=t.mOrders;
    Field(*a,static_cast<PlatoonTask&>(t));
    Field(*a,t.mGoal);
    Field(*a,t.mExtra.mPoint50);
    Field(*a,t.mExtra.mStrings);
    Field(*a,t.mRoute);
    Value(*a,t.mMoving);
    Value(*a,o.mRadius);
    Field<WeakPtr<Unit>>(*a,o.mTarget);
    Value(*a,t.mElapsed);
    Value(*a,t.mExtra.mUnknownB0);
    Value(*a,t.mMergeTime);
    if constexpr (land) Value(*a,t.mAbilityTime);
    Value(*a,t.mCarrierTime);
    TransferUnowned(*a,o.mStrategy);                                          // 0x8ec060, 0x8ec0c0
    Field(*a,t.mData.mFriendly);
    Field(*a,t.mData.mHostile);
    Field(*a,t.mData.mInputs);
    Field(*a,t.mData.mOutputs);
    Value(*a,t.mDecision.mAction);
    Value(*a,t.mThinkCount);
    Value(*a,t.mChecked);
    Field(*a,o.mOrigin);

    auto location=[&] {
        Value(*a,o.mSearchRadius);
        if constexpr (land) Value(*a,o.mHasEngineer);
        Field(*a,t.mPosition);
        Field(*a,o.mCategory);
    };
    if constexpr (!land) location();
    constexpr int shift=land ? 1:0;
    if (version>shift) {
        if constexpr (std::is_same_v<Plan,Air>) {
            if constexpr (std::is_same_v<A,ReadArchive>) a->ReadString(&o.mName);
            else a->WriteString(o.mName);
        }
        if constexpr (land) Value(*a,t.mDecision.mLandFlag74);
        Value(*a,t.mDecision.mAttacked);
        if constexpr (std::is_same_v<Plan,Air>) EnumField<ELayer>(*a,o.mMode);
    }
    if (version>shift+1) Field(*a,o.mUnits);
    if (version>shift+2) Field(*a,o.mAll);
    if (version>shift+3) {
        Value(*a,o.mAggressiveness);
        if constexpr (std::is_same_v<A,ReadArchive>) a->ReadUInt(&t.mTrainingCount);
        else a->WriteUInt(t.mTrainingCount);
    }
    if constexpr (land) location();
}
} // namespace

void RegisterNeural() {
    ENTITYSET_RegisterReflection();
    ENTITYCATEGORY_RegisterReflection();
    SIM_RegisterEnums();
    STRATEGY_RegisterArchive();
    RTYPE_RegisterStringVector();
    RTYPE_RegisterVector<float>(".?AV?$vector@MV?$allocator@M@std@@@std@@");
    RTYPE_RegisterVector<Vector3>(
        ".?AV?$vector@V?$Vector3@M@Wm3@@V?$allocator@V?$Vector3@M@Wm3@@@std@@@std@@");
    Register<Air,false,4>("PlatoonNeuralAirAttackTask",".?AVPlatoonNeuralAirAttackTask@Moho@@",
        Fields<Air,ReadArchive>,Fields<Air,WriteArchive>);
    Register<Land,false,5>("PlatoonNeuralLandAttackTask",".?AVPlatoonNeuralLandAttackTask@Moho@@",
        Fields<Land,ReadArchive>,Fields<Land,WriteArchive>);
    Register<Naval,false,4>("PlatoonNeuralNavalAttackTask",".?AVPlatoonNeuralNavalAttackTask@Moho@@",
        Fields<Naval,ReadArchive>,Fields<Naval,WriteArchive>);
}
} // namespace Moho::plan_archive
