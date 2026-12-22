#include "AiGlobalArchive.h"
#include "AiSkirmishGlobalUtility.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "EntitySet.h"
#include "MathReflect.h"
#include "Platoon.h"
#include "RWeakPtrType.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimArmyReflect.h"
#include "SimReflect.h"
#include "SimVectorCount.h"
#include "Unit.h"
#include "gpg/RVectorType.h"

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::SimArmy> = ".PAVSimArmy@Moho@@";
template<> inline constexpr const char* PointerDescriptor<Moho::CPlatoon> = ".PAVCPlatoon@Moho@@";

// 0x8822f0, 0x882440 and 0x941480, 0x941580. Pointer entries go directly
// through the tracking table. No record for the pointer slot is written.
template<class T> static void ReadLinks(ReadArchive* a,void* p) {
    unsigned n;
    a->ReadUInt(&n);
    std::vector<T*> list(Moho::SimVectorCount<4>(n));                        // 0x883c90, 0x942a10
    for (auto*& item:list) Moho::archive_fields::TransferUnowned(*a,item);
    list.swap(*static_cast<std::vector<T*>*>(p));
}
template<class T> static void WriteLinks(WriteArchive* a,void* p) {
    auto& list=*static_cast<std::vector<T*>*>(p);
    a->WriteUInt(static_cast<unsigned>(list.size()));
    for (auto* item:list) Moho::archive_fields::TransferUnowned(*a,item);
}
template<> void RVectorType<Moho::SimArmy*>::Load(ReadArchive* a,void* p,int,RRef*) {
    ReadLinks<Moho::SimArmy>(a,p);
}
template<> void RVectorType<Moho::SimArmy*>::Save(WriteArchive* a,void* p,int,RRef*) {
    WriteLinks<Moho::SimArmy>(a,p);
}
template<> void RVectorType<Moho::CPlatoon*>::Load(ReadArchive* a,void* p,int,RRef*) {
    ReadLinks<Moho::CPlatoon>(a,p);
}
template<> void RVectorType<Moho::CPlatoon*>::Save(WriteArchive* a,void* p,int,RRef*) {
    WriteLinks<Moho::CPlatoon>(a,p);
}
} // namespace gpg

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

template<class T> void RegisterWeakList(const char* link,const char* list) {
    using Slot=ScopedWeakPtr<T>;
    static_assert(sizeof(Slot)==sizeof(WeakPtr<T>) && std::is_standard_layout_v<Slot>);
    RTYPE_Register(&typeid(Slot),RTYPE_Of<WeakPtr<T>>(),link);
    RTYPE_RegisterVector<Slot>(list);
}

template<class A> void Points(A* a,void* p,int,RRef*) {                      // 0x943900, 0x9439a0
    auto& set=*static_cast<SkirmishPositions*>(p);
    Field(*a,set.center);
    Field(*a,set.points);
    for (int* value:{&set.jumps,&set.step}) {
        if constexpr (std::is_same_v<A,ReadArchive>) {
            unsigned n;
            a->ReadUInt(&n);
            *value=static_cast<int>(n);
        } else a->WriteUInt(static_cast<unsigned>(*value));
    }
}

template<class A> void Fields(A* a,void* p,int,RRef*) {                      // 0x9462e0, 0x9464d0
    auto& u=*static_cast<AiSkirmishGlobalUtility*>(p);
    RRef owner{};
    if constexpr (std::is_same_v<A,ReadArchive>) ReadSim(*a,u.mSim,&owner);
    else WriteSim(*a,u.mSim,&owner);
    Value(*a,u.mActive);
    Field(*a,u.mWaiting);
    Value(*a,u.mLastGranted);
    auto number=[&](unsigned& value) {
        int n=static_cast<int>(value);
        Value(*a,n);
        if constexpr (std::is_same_v<A,ReadArchive>) value=static_cast<unsigned>(n);
    };
    number(u.mConditionArmy);
    Value(*a,u.mLastTick);
    Field(*a,u.mPositions);
    Field(*a,u.mDepositPoints);
    Field(*a,u.mExpansionQueue);
    Value(*a,u.mLastExpansionTick);
    Value(*a,u.mLandMap);
    Value(*a,u.mAmphibiousMap);
    Value(*a,u.mResearchRequired);
    Value(*a,u.mFogOfWar);
    // The current platoon and its remaining wait are transient. The queue
    // follows the map flags, and the idle-unit queue is the final field.
    Field(*a,u.mPlatoonQueue);
    number(u.mLastPlatoonTick);
    Field(*a,u.mPending);
}
} // namespace

void SKIRMISH_RegisterGlobalArchive() {
    SIM_RegisterReflection();
    ARMY_RegisterSim();
    ENTITYSET_RegisterReflection();
    CPlatoon::RegisterReflection();
    MATH_RegisterReflection();
    RTYPE_RegisterVector<Vector3>(
        ".?AV?$vector@V?$Vector3@M@Wm3@@V?$allocator@V?$Vector3@M@Wm3@@@std@@@std@@");
    static BlueprintType<SkirmishPositions> query(
        "PositionQueryPositions",".?AUPositionQueryPositions@Moho@@",nullptr); // 0x93f1f0
    static SerSaveLoadHelper<SkirmishPositions> points(Points<ReadArchive>,Points<WriteArchive>);
    RTYPE_RegisterVector<SkirmishPositions>(
        ".?AV?$vector@UPositionQueryPositions@Moho@@V?$allocator@UPositionQueryPositions@Moho@@@std@@@std@@");
    RPointerType<SimArmy>::Get();
    RPointerType<CPlatoon>::Get();
    RTYPE_RegisterVector<SimArmy*>(
        ".?AV?$vector@PAVSimArmy@Moho@@V?$allocator@PAVSimArmy@Moho@@@std@@@std@@");
    RTYPE_RegisterVector<CPlatoon*>(
        ".?AV?$vector@PAVCPlatoon@Moho@@V?$allocator@PAVCPlatoon@Moho@@@std@@@std@@");
    static RWeakPtrType<CPlatoon> weak(".?AV?$WeakPtr@VCPlatoon@Moho@@@Moho@@");
    RegisterWeakList<CPlatoon>(".?AV?$WeakPtr@VCPlatoon@Moho@@@Moho@@",
        ".?AV?$vector@V?$WeakPtr@VCPlatoon@Moho@@@Moho@@"
        "V?$allocator@V?$WeakPtr@VCPlatoon@Moho@@@Moho@@@std@@@std@@");
    RegisterWeakList<Unit>(".?AV?$WeakPtr@VUnit@Moho@@@Moho@@",
        ".?AV?$vector@V?$WeakPtr@VUnit@Moho@@@Moho@@"
        "V?$allocator@V?$WeakPtr@VUnit@Moho@@@Moho@@@std@@@std@@");
    static BlueprintType<AiSkirmishGlobalUtility> type(
        "AiSkirmishGlobalUtility",".?AVAiSkirmishGlobalUtility@Moho@@",
        [](auto& t) { t.Defaults(); t.mVersion=1; });                         // 0x93f440
    static SerSaveLoadHelper<AiSkirmishGlobalUtility> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho