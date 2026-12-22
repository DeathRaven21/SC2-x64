#include "AiManagerArchive.h"
#include "AiEventVector.h"
#include "AiItemLinks.h"
#include "AiSkirmishBaseState.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "BoundsReflect.h"
#include "CAiBrain.h"
#include "EntitySet.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishManager;

void Items(ReadArchive& a,Manager& m) {                                      // 0x951f10
    unsigned count=0;
    a.ReadUInt(&count);
    // An in-place read appends even if the manager already has items.
    // Keep duplicate slots, but claim the allocation only on its first
    // owning occurrence. Unit links can have loaded it before this task.
    for (unsigned i=0;i<count;++i) {
        RRef owner{};
        auto* info=a.ReadPointer(&owner);
        AiSkirmishItem* item=nullptr;
        if (info->mObj) {
            auto ref=REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<AiSkirmishItem>());
            item=static_cast<AiSkirmishItem*>(ref.mObj);
            if (item && info->mState==kTrackUnowned) {
                m.mOwnedItems.emplace_back(item);
                info->mState=kTrackOwned;
            }
        }
        AppendEventLink(m.mItems,item);
    }
}

void Items(WriteArchive& a,const Manager& m) {                               // 0x952050
    a.WriteUInt(unsigned(m.mItems.size()));
    for (auto* item:m.mItems) {
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(item),kTrackOwned,&owner);
    }
}

template<class A> void Fields(A* a,void* p,int,RRef*) {
    auto& m=*static_cast<Manager*>(p);
    Field(*a,static_cast<CTask&>(m));
    TransferUnowned(*a,m.mBrain);
    Items(*a,m);
    Value(*a,m.mEnabled);
    Value(*a,m.mSort);
    Value(*a,m.mUnknown2e);
    if constexpr (std::is_same_v<A,ReadArchive>) {
        int period=0;
        a->ReadInt(&period);
        m.mPeriod=unsigned(period);
        a->ReadUInt(&m.mNext);
        a->ReadString(&m.mBaseName);
    } else {
        a->WriteInt(int(m.mPeriod));
        a->WriteUInt(m.mNext);
        a->WriteString(m.mBaseName);
    }
}

template<class T,class A> void Derived(A* a,void* p,int,RRef*) {
    auto& m=*static_cast<T*>(p);
    Field(*a,static_cast<Manager&>(m));
    if constexpr (std::is_same_v<T,AiFormSkirmishManager>) {                  // 0x9523b0, 0x952440
        Value(*a,m.mUnknown54);
        Field(*a,m.mUnknown58);
    } else {
        Field(*a,m.mUnits);                                                   // 0x9522a0, 0x952320
        if constexpr (std::is_same_v<T,AiEngineerSkirmishManager>)            // 0x952170, 0x952200
            Value(*a,m.mCount);
    }
}

template<class T> void Register(const char* name,const char* descriptor) {
    static BlueprintType<T> type(name,descriptor,[](auto& t) {
        t.Defaults();
        t.template Base<Manager>();
        t.mVersion=1;
    });
    static SerSaveLoadHelper<T> save(Derived<T,ReadArchive>,Derived<T,WriteArchive>);
}
} // namespace

void STRATEGY_RegisterManagers() {
    TASK_RegisterReflection();
    ENTITYSET_RegisterReflection();
    BOUNDS_RegisterReflection();
    STRATEGY_RegisterItemLinks();
    static BlueprintType<Manager> type("AiSkirmishManager",".?AVAiSkirmishManager@Moho@@",
        [](auto& t){ t.mVersion=1; t.template Base<CTask>(); });             // 0x94db80
    static SerSaveLoadHelper<Manager> save(Fields<ReadArchive>,Fields<WriteArchive>);
    Register<AiEngineerSkirmishManager>("AiEngineerSkirmishManager",           // 0x94e540
        ".?AVAiEngineerSkirmishManager@Moho@@");
    Register<AiFactorySkirmishManager>("AiFactorySkirmishManager",             // 0x94f2c0
        ".?AVAiFactorySkirmishManager@Moho@@");
    Register<AiFormSkirmishManager>("AiFormSkirmishManager",                   // 0x94f5d0
        ".?AVAiFormSkirmishManager@Moho@@");
}
} // namespace Moho