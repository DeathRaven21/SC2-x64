#include "AiStrategyArchive.h"
#include "AiBaseArchive.h"
#include "AiEventArchive.h"
#include "AiStrategyVector.h"
#include "AiStrategyPoints.h"
#include "AiTeamArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "CAiBrain.h"
#include "SkirmishBlueprint.h"
#include "gpg/RSharedPointerType.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishStrategicManager;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {             // 0x967b00
    out->SetUnowned(REF_MakeDynamic(new Manager),0);
}

template<class T> T* Take(ReadArchive& a,std::vector<std::unique_ptr<T>>& owners) {
    RRef owner{};
    auto* info=a.ReadPointer(&owner);
    if (!info->mObj) return nullptr;
    auto* value=static_cast<T*>(REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<T>()).mObj);
    if (info->mState==kTrackOwned) throw std::runtime_error("duplicate strategic manager owner");
    info->mState=kTrackOwned;
    std::unique_ptr<T> storage(value);
    owners.push_back(std::move(storage));
    return value;
}
template<class T> void Give(WriteArchive& a,T* value) {
    RRef owner{};
    a.WritePointer(REF_MakeDynamic(value),kTrackOwned,&owner);
}

void Bases(ReadArchive& a,Manager& manager) {
    unsigned count=0;
    a.ReadUInt(&count);
    for (unsigned i=0;i<count;++i) {
        std::string name;
        a.ReadString(&name);
        manager.mBases[name]=Take(a,manager.mOwnedBases);
    }
}
void Bases(WriteArchive& a,Manager& manager) {
    a.WriteUInt(unsigned(manager.mBases.size()));
    for (auto& base:manager.mBases) {
        a.WriteString(base.first);
        Give(a,base.second);
    }
}
void Defenses(ReadArchive& a,Manager& manager) {
    unsigned count=0;
    a.ReadUInt(&count);
    for (unsigned i=0;i<count;++i) strategy_vector::Append(manager.mDefensivePoints,Take(a,manager.mOwnedPoints));
}
void Defenses(WriteArchive& a,Manager& manager) {
    a.WriteUInt(unsigned(manager.mDefensivePoints.size()));
    for (auto* point:manager.mDefensivePoints) Give(a,point);
}
void Team(ReadArchive& a,Manager& manager) {
    RRef owner{};
    SER_ReadShared(a,manager.mTeamOwner,&owner);                               // 0x975ae0
    manager.mTeam=manager.mTeamOwner.get();
}
void Team(WriteArchive& a,Manager& manager) {
    RRef owner{};
    a.WritePointer(REF_MakeDynamic(manager.mTeam),kTrackShared,&owner);        // 0x974750
}

template<class Archive> void Fields(Archive* a,void* p,int version,RRef*) {  // 0x971070, 0x9719c0
    auto& m=*static_cast<Manager*>(p);
    Field(*a,static_cast<CScriptObject&>(m));
    Field(*a,static_cast<CTask&>(m));
    TransferUnowned(*a,m.mBrain);
    Bases(*a,m);
    TransferUnowned(*a,m.mArchetype);
    TransferOwned(*a,m.mEvents);
    Defenses(*a,m);
    TransferOwned(*a,m.mResources);
    Field(*a,m.mFlags);
    int expansions=int(m.mExpansionCount);
    Value(*a,expansions);
    if constexpr (std::is_same_v<Archive,ReadArchive>) m.mExpansionCount=unsigned(expansions);
    Field(*a,m.mScoutPoints);
    Value(*a,m.mTargetTicks);
    if (version>0) {
        Value(*a,m.mLeaderTicks);
        Value(*a,m.mThreatTicks);
        Team(*a,m);
    }
    if (version>1) {
        Field(*a,m.mTargetPreference);
        Value(*a,m.mNeedRadar);
    }
    Value(*a,m.mDifficulty);
    Field(*a,m.mClearExpansionPosition);
    Field(*a,m.mAttackTargets);
    Field(*a,m.mAttackOrigin);
    Field(*a,m.mSharedInstances);
    Value(*a,m.mUnknownEC);
    Value(*a,m.mStartupTarget);
    Value(*a,m.mStartupCount);
    Value(*a,m.mUseAlternateBehaviors);
}

// The command spending interface precedes both reflected bases in the
// native class. Measure each subobject on an actual, unscheduled manager.
template<class T> void Base(RType& type,Manager& object) {
    auto* part=static_cast<T*>(&object);
    auto offset=reinterpret_cast<char*>(part)-reinterpret_cast<char*>(&object);
    auto* parent=RTYPE_Of<T>();
    type.AddBase({parent->GetName(),parent,int(offset)});
}
} // namespace

void STRATEGY_RegisterArchive() {
    STRATEGY_RegisterBases();
    STRATEGY_RegisterEvents();
    STRATEGY_RegisterPoints();
    STRATEGY_RegisterTeams();
    static BlueprintType<Manager> type("AiSkirmishStrategicManager",
        ".?AVAiSkirmishStrategicManager@Moho@@",[](auto& t) {                  // 0x967960
            Manager probe;
            t.mVersion=2;
            Base<CScriptObject>(t,probe);
            Base<CTask>(t,probe);
        });
    static SerConstructHelper<Manager> create(Construct,[](void* p){delete static_cast<Manager*>(p);});
    static SerSaveLoadHelper<Manager> serializer(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
