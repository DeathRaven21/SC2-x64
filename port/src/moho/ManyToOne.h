#pragma once
#include "ScopedWeakPtr.h"
#include "WeakObject.h"

namespace Moho {
// Each projectile or beam has a single recipient at +0x2c8. When a task
// goes away, both listener bases invalidate all their outstanding links.
template<class Event>
class ManyToOneListener : public WeakObject {
public:
    virtual void OnEvent(Event)=0;
    static ManyToOneListener* FromWeakHead(WeakLink** head) {
        return static_cast<ManyToOneListener*>(reinterpret_cast<WeakObject*>(head));
    }
protected:
    ~ManyToOneListener()=default;
};

template<class Event>
class ManyToOneBroadcaster {
public:
    using Recipient=ManyToOneListener<Event>;
    void Set(Recipient* task) { mListener.Set(task); }
    Recipient* Get() const { return mListener.Get(); }
    void Notify(Event event) { if (auto* task=Get()) task->OnEvent(event); }

    ScopedWeakPtr<Recipient> mListener;
};
} // namespace Moho
