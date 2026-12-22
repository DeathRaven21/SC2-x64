#include "AiEventArchive.h"
#include "AiEventVector.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishTypes.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "CAiBrain.h"
#include "SkirmishBlueprint.h"
#include <stdexcept>

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Event=AiSkirmishEvent;
using Response=AiSkirmishResponse;
using Manager=AiSkirmishEventManager;

template<class T> void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {
    out->SetUnowned(REF_MakeDynamic(new T),0);                                // 0x934c00, 0x935490, 0x936600
}
template<class T> void RegisterConstructor() {
    static SerConstructHelper<T> helper(Construct<T>,[](void* p){ delete static_cast<T*>(p); });
}

void UInt(ReadArchive& a,unsigned& value) { a.ReadUInt(&value); }
void UInt(WriteArchive& a,unsigned value) { a.WriteUInt(value); }

template<class T> void AppendLinks(ReadArchive& a,std::vector<T*>& links) {
    unsigned size=0;
    a.ReadUInt(&size);
    for (unsigned i=0;i<size;++i) {
        T* value=nullptr;
        TransferUnowned(a,value);
        AppendEventLink(links,value);
    }
}
template<class T> void AppendLinks(WriteArchive& a,const std::vector<T*>& links) {
    a.WriteUInt(unsigned(links.size()));
    for (auto* value:links) TransferUnowned(a,value);
}

template<class Archive> void Trigger(Archive* a,void* p,int,RRef*) {           // 0x93cb70, 0x93cd10
    auto& event=*static_cast<Event*>(p);
    Field(*a,event.mSpec);
    Value(*a,event.mCount);
    Value(*a,event.mTriggered);
    Field(*a,event.mCategory);
    AppendLinks(*a,event.mResponses);
    UInt(*a,event.mUnknown0C);
    TransferUnowned(*a,event.mBase);
}

template<class Archive> void Action(Archive* a,void* p,int,RRef*) {            // 0x93ce50, 0x93cef0
    auto& response=*static_cast<Response*>(p);
    TransferUnowned(*a,response.mBrain);
    Value(*a,response.mExhausted);
    Field(*a,response.mEvents);
    UInt(*a,response.mUnknown0C);
    auto* spec=const_cast<RAiSkirmishResponseBlueprint*>(response.mBlueprint);
    TransferUnowned(*a,spec);
    if constexpr (std::is_same_v<Archive,ReadArchive>) response.mBlueprint=spec;
    Value(*a,response.mCount);
}

// The serialized map already contains the trigger index. Its second pass
// repeats the keys and claims ownership of the same event objects. Keep
// the flat list of owners separate from the borrowed index and repeat queue.
template<class T> void AddOwner(ReadArchive& a,std::vector<std::unique_ptr<T>>& owners) {
    RRef parent{};
    auto* info=a.ReadPointer(&parent);
    T* object=nullptr;
    if (info->mObj) {
        object=static_cast<T*>(REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<T>()).mObj);
        if (info->mState==kTrackOwned)
            throw std::runtime_error("duplicate skirmish event or response owner");
        info->mState=kTrackOwned;
    }
    std::unique_ptr<T> value(object);
    owners.push_back(std::move(value));
}
void Owners(ReadArchive& a,Manager& manager) {
    unsigned groups=0;
    a.ReadUInt(&groups);
    for (unsigned i=0;i<groups;++i) {
        int key=0;
        unsigned count=0;
        a.ReadInt(&key);
        a.ReadUInt(&count);
        for (unsigned j=0;j<count;++j) AddOwner(a,manager.mOwnedEvents);
    }
    unsigned responses=0;
    a.ReadUInt(&responses);
    for (unsigned i=0;i<responses;++i) AddOwner(a,manager.mResponses);
}
void Owners(WriteArchive& a,const Manager& manager) {
    a.WriteUInt(unsigned(manager.mEvents.size()));
    for (const auto& group:manager.mEvents) {
        a.WriteInt(group.first);
        a.WriteUInt(unsigned(group.second.size()));
        for (auto* event:group.second) {
            RRef parent{};
            a.WritePointer(REF_MakeDynamic(event),kTrackOwned,&parent);
        }
    }
    a.WriteUInt(unsigned(manager.mResponses.size()));
    for (const auto& action:manager.mResponses) TransferOwned(a,action);
}

template<class Archive> void Fields(Archive* a,void* p,int,RRef*) {            // 0x93cfc0, 0x93d4b0
    auto& manager=*static_cast<Manager*>(p);
    Field(*a,static_cast<CTask&>(manager));
    TransferUnowned(*a,manager.mBrain);
    UInt(*a,manager.mUnknown1C);
    UInt(*a,manager.mUnknown20);
    Field(*a,manager.mEvents);
    Owners(*a,manager);
    int period=int(manager.mPeriod),elapsed=int(manager.mElapsed);
    Value(*a,period);
    UInt(*a,manager.mNextEvent);
    Value(*a,elapsed);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        manager.mPeriod=unsigned(period);
        manager.mElapsed=unsigned(elapsed);
    }
    AppendLinks(*a,manager.mRepeat);
}
} // namespace

void STRATEGY_RegisterEvents() {
    STRATEGY_RegisterEventLinks();
    TASK_RegisterReflection();
    CAiBrain::RegisterReflection();
    UNIT_RegisterAiLinks();
    SKIRMISH_RegisterReflection();
    ENTITYCATEGORY_RegisterReflection();
    static BlueprintType<Manager> type("AiSkirmishEventManager",".?AVAiSkirmishEventManager@Moho@@",
        [](auto& t){ t.mVersion=1; t.template Base<CTask>(); });               // 0x936410
    RegisterConstructor<Event>();
    RegisterConstructor<Response>();
    RegisterConstructor<Manager>();
    static SerSaveLoadHelper<Event> trigger(Trigger<ReadArchive>,Trigger<WriteArchive>);
    static SerSaveLoadHelper<Response> action(Action<ReadArchive>,Action<WriteArchive>);
    static SerSaveLoadHelper<Manager> fields(Fields<ReadArchive>,Fields<WriteArchive>);
}
} // namespace Moho
