#pragma once
#include "ScriptEvent.h"
#include "UnitEconomy.h"
#include "ScopedWeakPtr.h"

namespace Moho {
// The weak list gives issue order independent of the economy request ring.
// Lua and archive events belong to the unit. Other callers can retain ownership.
class CEconomyEvent final : public CScriptEvent {
public:
    CEconomyEvent()=default;                                                   // 0x8a6d40
    CEconomyEvent(Unit&,float energy,float mass,float seconds,const LuaObject& callback={});
    ~CEconomyEvent() override;                                                  // 0x8a6d90
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;
    bool IsDone() const { return !mRemaining; }                                // 0x8a6980
    void Tick();                                                              // 0x8a6e30
    static CEconomyEvent* FromWeakHead(WeakLink** head) {
        return static_cast<CEconomyEvent*>(CScriptObject::FromWeakHead(head));
    }

    ScopedWeakPtr<Unit> mUnit;
    SEconValue mCost;
    std::unique_ptr<CEconRequest> mRequest;
    LuaObject mCallback;
    int mRemaining=0,mDuration=0;
};

// Detach removes the weak link. The caller receives ownership only if
// the unit owned the event. Relink moves the link and any such ownership.
std::unique_ptr<CEconomyEvent> DetachEconomyEvent(CEconomyEvent&);
void RelinkEconomyEvent(Unit&,CEconomyEvent&);
CEconomyEvent& AdoptEconomyEvent(Unit&,std::unique_ptr<CEconomyEvent>);
void TickUnitEconomyEvents(Unit&);
} // namespace Moho
