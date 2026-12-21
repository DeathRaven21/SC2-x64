#include "econeventser_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/EconomyEvent.h"
#include "../src/moho/EconomyEventArchive.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"
extern "C" {
#include <lua.h>
}

namespace econeventser {
using namespace Moho;
using namespace gpg;
void Request(CEconomyEvent& e) {
    SerConstructResult made;
    RRef owner{};
    RTYPE_Of<CEconRequest>()->mSerLoadConstruct(nullptr,0,&owner,&made);
    e.mRequest.reset(static_cast<CEconRequest*>(made.mObj));
}

// The callback can move a later event, remove itself, or let the caller
// keep a detached event alive. A unit must never tick a transferred event
// through its stale snapshot, nor free a host-owned event.
struct Mutation {
    Unit a,b;
    ScopedWeakPtr<CEconomyEvent> current,moved,dropped;
    std::unique_ptr<CEconomyEvent> saved;
    static int OnProgress(lua_State* state) {
        auto& self=*static_cast<Mutation*>(lua_touserdata(state,lua_upvalueindex(1)));
        auto& next=*self.moved.Get();
        RelinkEconomyEvent(self.b,next);
        self.saved=DetachEconomyEvent(*self.dropped.Get());
        DetachEconomyEvent(*self.current.Get()).reset();
        return 0;
    }
    static CEconomyEvent* Add(Unit& unit) {
        auto e=std::make_unique<CEconomyEvent>();
        Request(*e);
        e->mDuration=e->mRemaining=1;
        return &AdoptEconomyEvent(unit,std::move(e));
    }
    void Run(lua_State* state) {
        current.Set(Add(a));
        moved.Set(Add(a));
        dropped.Set(Add(a));
        lua_pushlightuserdata(state,this);
        lua_pushcclosure(state,OnProgress,1);
        current.Get()->mCallback=LuaObject(state,-1);
        lua_pop(state,1);
        TickUnitEconomyEvents(a);
        Check(!current.Get() && a.mEconomyEvents.empty() && a.mLifecycle->mOwnedEvents.empty());
        Check(saved && saved.get()==dropped.Get() && !saved->mUnit.Get() && !saved->IsDone());
        Check(moved.Get() && moved.Get()->mUnit.Get()==&b && !moved.Get()->IsDone());
        Check(b.mLifecycle->mOwnedEvents.size()==1 && b.mEconomyEvents.size()==1);
        AdoptEconomyEvent(b,std::move(saved));
        RelinkEconomyEvent(b,*moved.Get());
        Check(b.mEconomyEvents[1].Get()==moved.Get());
        TickUnitEconomyEvents(b);
        Check(moved.Get()->IsDone() && dropped.Get()->IsDone());
        b.mLifecycle.reset();
        Check(!moved.Get() && !dropped.Get() && b.mEconomyEvents.empty());
        CEconomyEvent external;
        RelinkEconomyEvent(b,external);
        RelinkEconomyEvent(a,external);
        Check(b.mEconomyEvents.empty() && a.mEconomyEvents.size()==1);
        Check(!DetachEconomyEvent(external) && a.mEconomyEvents.empty() && !external.mUnit.Get());
    }
};

struct Native {
    Unit actor;
    RType* event=nullptr;
    Native() {
        ECON_RegisterEventArchive();
        ECON_RegisterEventArchive();
        SER_RunHelpers();
        event=bptest::Describe<CEconomyEvent>();
        auto* ptr=bptest::Describe<CEconomyEvent*>();
        Check(RTYPE_Of<WeakPtr<IUnit>>()!=nullptr);
        CEconomyEvent records[3];
        CScriptObject& script=records[0];
        auto ref=script.GetDerivedObjectRef();
        Check(script.GetClass()==event && ref.mObj==records && ref.mType==event);
        bptest::TestPointerSlot(ptr,records);
        ScriptState vm;
        Mutation{}.Run(vm.Get());
    }
    std::unique_ptr<CEconomyEvent> Make() {
        SerConstructResult made;
        RRef owner{};
        event->mSerLoadConstruct(nullptr,0,&owner,&made);
        Check(made.mObj && made.mType==event && made.mState==kTrackUnowned);
        auto* p=static_cast<CEconomyEvent*>(made.mObj);
        p->mUnit.Set(&actor);
        return std::unique_ptr<CEconomyEvent>(p);
    }
    void Populate(CEconomyEvent& e,Data d,U j) {
        e.mSet=d.IsSet(j);
        e.mRemaining=d.Remaining(j);
        e.mDuration=d.Duration(j);
        for (U k=0;k<3;++k) e.mCost[k]=d.Amount(j,k);
        if (d.HasRequest(j)) {
            Request(e);
            for (U k=0;k<3;++k) {
                e.mRequest->mRequested[k]=d.Amount(j,k+3);
                e.mRequest->mAvailable[k]=d.Amount(j,k+6);
            }
        }
    }
    void Verify(CEconomyEvent& e,Data d,U j) {
        Check(e.mUnit.Get()==&actor && e.mSet==d.IsSet(j));
        Check(e.mRemaining==d.Remaining(j) && e.mDuration==d.Duration(j));
        Check(e.IsDone()==!d.Remaining(j));
        for (U k=0;k<3;++k) Check(e.mCost[k]==d.Amount(j,k));
        Check(bool(e.mRequest)==d.HasRequest(j));
        if (e.mRequest) {
            for (U k=0;k<3;++k) {
                Check(e.mRequest->mRequested[k]==d.Amount(j,k+3));
                Check(e.mRequest->mAvailable[k]==d.Amount(j,k+6));
            }
        }
    }
    void Clear() {
        actor.mLifecycle.reset();
        Check(actor.mEconomyEvents.empty());
    }
    void Save(FILE* file,U i) {
        Data d{i};
        for (U j=0;j<d.Count();++j) Populate(AdoptEconomyEvent(actor,Make()),d,j);
        auto extra=Make();
        Populate(*extra,d,d.Extra());
        {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            RRef owner{};
            a.PreRegisterOwned(REF_MakeDynamic(&actor));
            if (d.Alias()) archive_fields::TransferUnowned(a,actor.mEconomyEvents.back().Get());
            UNIT_TransferEvents(a,actor);
            if (i%3==0) {
                archive_fields::TransferOwned(a,extra);
                a.WritePointer({nullptr,RTYPE_Of<CEconomyEvent*>()},kTrackOwned,&owner);
            } else event->mSerSave(&a,extra.get(),0,&owner);
        }
        Clear();
    }
    void Load(FILE* file,U i) {
        Data d{i};
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        RRef owner{};
        a.PreRegister(REF_MakeDynamic(&actor));
        CEconomyEvent* alias=nullptr;
        if (d.Alias()) archive_fields::TransferUnowned(a,alias);
        UNIT_TransferEvents(a,actor);
        Check(actor.mEconomyEvents.size()==d.Count());
        if (d.Count()) Check(actor.mLifecycle->mOwnedEvents.size()==d.Count());
        for (U j=0;j<d.Count();++j) Verify(*actor.mEconomyEvents[j].Get(),d,j);
        if (d.Alias()) Check(alias==actor.mEconomyEvents.back().Get());
        std::unique_ptr<CEconomyEvent> extra;
        if (i%3==0) {
            archive_fields::TransferOwned(a,extra);
            Check(extra && !a.ReadPointer(&owner)->mObj);
        } else {
            extra=Make();
            Request(*extra);
            event->mSerLoad(&a,extra.get(),0,&owner);
        }
        Verify(*extra,d,d.Extra());
        Clear();
    }
};
} // namespace econeventser
int main(int argc,char** argv) {
    return entityser::Run<econeventser::Native>(argc>1?std::atoi(argv[1]):768);
}
