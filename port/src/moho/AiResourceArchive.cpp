#include "AiResourceArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "EntitySet.h"
#include "SimReflect.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishResourceManager;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {             // 0x956c30
    out->SetUnowned(REF_MakeDynamic(new Manager),0);
}
void SaveArgs(WriteArchive*,void*,int,RRef*,SerSaveConstructResult* out) {    // 0x956b10
    out->mState=kTrackUnowned;
}

void Load(ReadArchive* a,void* p,int,RRef*) {                                // 0x95d110
    auto& m=*static_cast<Manager*>(p);
    RRef owner{};
    ReadSim(*a,m.mSim,&owner);
    // The manager uses operator[] for both maps. Existing keys absent
    // from the stream survive a load into an initialized manager.
    unsigned count=0;
    a->ReadUInt(&count);
    for (unsigned i=0;i<count;++i) {
        EEconResource key{};
        Field(*a,key);
        auto& budget=m.mBudgets[key];
        RRef parent{};
        auto* info=a->ReadPointer(&parent);
        auto* value=info->mObj ? static_cast<AiResourceTypeManager*>(
            REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<AiResourceTypeManager>()).mObj) : nullptr;
        if (value && info->mState==kTrackOwned && value!=budget.get())
            throw std::runtime_error("resource budget has multiple owners");
        if (value) info->mState=kTrackOwned;
        if (value!=budget.get()) budget.reset(value);
    }
    a->ReadUInt(&count);
    for (unsigned i=0;i<count;++i) {
        unsigned key=0;
        a->ReadUInt(&key);
        AiResourceReservation value;
        Field(*a,value);
        m.mReservations[key]=value;
    }
    // These are pre-registered in place by EntitySetBase. A restored DB
    // references them when it rebuilds its list of active sets.
    Field(*a,m.mFactories);
    Field(*a,m.mProducers);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                               // 0x95d420
    auto& m=*static_cast<Manager*>(p);
    RRef owner{};
    WriteSim(*a,m.mSim,&owner);
    a->WriteUInt(unsigned(m.mBudgets.size()));
    for (auto& pair:m.mBudgets) {
        auto key=pair.first;
        Field(*a,key);
        TransferOwned(*a,pair.second);
    }
    a->WriteUInt(unsigned(m.mReservations.size()));
    for (auto& pair:m.mReservations) {
        a->WriteUInt(pair.first);
        auto value=pair.second;
        Field(*a,value);
    }
    Field(*a,m.mFactories);
    Field(*a,m.mProducers);
}
} // namespace

void STRATEGY_RegisterResources() {
    SIM_RegisterReflection();
    ENTITYSET_RegisterReflection();
    STRATEGY_RegisterBudgets();
    static BlueprintType<Manager> manager("AiSkirmishResourceManager",         // 0x9568f0
        ".?AVAiSkirmishResourceManager@Moho@@",[](auto& t){ t.mVersion=1; });
    static SerConstructHelper<Manager> create(Construct,[](void* p){ delete static_cast<Manager*>(p); });
    static SerSaveConstructHelper<Manager> args(SaveArgs);
    static SerSaveLoadHelper<Manager> fields(Load,Save);
}
} // namespace Moho
