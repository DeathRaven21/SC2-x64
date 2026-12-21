#pragma once
#include "gpg/Archive.h"
#include "gpg/DListNode.h"
#include <string>

namespace Moho {
template<class Event> class Broadcaster;

// A listener belongs to a single broadcaster at a time. Its owner manages
// its lifetime. In the original listener the ring follows the vtable pointer.
template<class Event>
class Listener : private gpg::DListNode {
    friend class Broadcaster<Event>;
public:
    Listener()=default;
    Listener(const Listener&)=delete;
    Listener& operator=(const Listener&)=delete;
    virtual void OnEvent(Event)=0;
    void Unsubscribe() { Unlink(); }                                          // 0x626510
    bool Subscribed() const { return !Empty(); }
protected:
    ~Listener() { Unsubscribe(); }
};

template<class Event>
class Broadcaster : private gpg::DListNode {
    using Entry=Listener<Event>;
public:
    Broadcaster()=default;
    Broadcaster(const Broadcaster&)=delete;
    Broadcaster& operator=(const Broadcaster&)=delete;
    ~Broadcaster() { while (!Empty()) mNext->Unlink(); }
protected:
    void UnlinkSentinel() { Unlink(); }
public:

    void Subscribe(Entry& entry) { entry.MoveToTailOf(this); }
    // 0x7f5620 first detaches the entire original ring. Move each listener
    // back before its callback. A callback may unsubscribe another listener
    // still waiting or add a new one for a later event.
    void Notify(Event event) {
        if (Empty()) return;
        Broadcaster pending;
        pending.mNext=mNext;
        pending.mPrev=mPrev;
        pending.mNext->mPrev=pending.mPrev->mNext=&pending;
        mNext=mPrev=this;
        while (!pending.Empty()) {
            auto* current=static_cast<Entry*>(pending.mNext);
            Subscribe(*current);
            current->OnEvent(event);
        }
    }
    Entry* First() { return Empty() ? nullptr : static_cast<Entry*>(mNext); }
    Entry* Next(Entry& entry) {
        return entry.mNext==this ? nullptr : static_cast<Entry*>(entry.mNext);
    }
};

template<class Event>
class RListenerRType final : public gpg::RType {
    std::string name;
public:
    using Entry=Listener<Event>;
    static gpg::ReadArchive& ReadReference(gpg::ReadArchive& a,Entry*& out,gpg::RRef* owner) { // 0x69d510
        auto* found=a.ReadPointer(owner);
        out=nullptr;
        if (found->mObj) {
            auto ref=gpg::REF_UpcastStatic({found->mObj,found->mType},gpg::RTYPE_Of<Entry>());
            out=static_cast<Entry*>(ref.mObj);
        }
        return a;
    }
    static gpg::WriteArchive& WriteReference(gpg::WriteArchive& a,Entry* entry,gpg::RRef* owner) { // 0x69d570
        a.WritePointer(gpg::REF_MakeDynamic(entry),gpg::kTrackUnowned,owner);
        return a;
    }

    explicit RListenerRType(const char* descriptor) {
        gpg::RTYPE_Register(&typeid(Listener<Event>),this,descriptor);
    }
    const char* GetName() const override { return name.c_str(); }
    void Init() override {
        mSize=sizeof(Listener<Event>);
        name=std::string("Listener<")+gpg::RTYPE_Of<Event>()->GetName()+">";
    }
};

template<class Event>
class RBroadcasterRType final : public gpg::RType {
    using Channel=Broadcaster<Event>;
    using Entry=Listener<Event>;
    std::string name;

    // Pointers are terminated by a null reference. Loading moves the same
    // live listeners from their previous rings, preserving archive order.
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef* owner) {        // 0x6262c0
        auto& channel=*static_cast<Channel*>(p);
        for (;;) {
            Entry* item;
            RListenerRType<Event>::ReadReference(*a,item,owner);
            if (!item) break;
            channel.Subscribe(*item);
        }
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef* owner) {       // 0x6263a0
        auto& channel=*static_cast<Channel*>(p);
        for (auto* l=channel.First();l;l=channel.Next(*l))
            RListenerRType<Event>::WriteReference(*a,l,owner);
        RListenerRType<Event>::WriteReference(*a,nullptr,owner);
    }

public:
    explicit RBroadcasterRType(const char* descriptor) {
        gpg::RTYPE_Register(&typeid(Channel),this,descriptor);
    }
    const char* GetName() const override { return name.c_str(); }
    void Init() override {
        mSize=sizeof(Channel);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
        name=std::string("Broadcaster<")+gpg::RTYPE_Of<Event>()->GetName()+">";
    }
};

template<class Event>
void RegisterBroadcaster(const char* broadcaster,const char* listener) {
    static RBroadcasterRType<Event> channel(broadcaster);
    static RListenerRType<Event> receiver(listener);
}
} // namespace Moho
