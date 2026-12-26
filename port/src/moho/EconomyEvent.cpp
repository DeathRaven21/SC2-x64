#include "EconomyEvent.h"
#include "EconomyEventLua.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitLifecycle.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
void Progress(const LuaObject& callback,const LuaObject& unit,float progress) { // 0x8a7990
    auto* state=callback.State();
    int top=lua_gettop(state);
    if (callback.Push()) {
        if (!unit.PushArgument(state).State()) lua_pushnil(state);
        lua_pushnumber(state,progress);
        lua_pcall(state,2,0,0);
    }
    lua_settop(state,top);
}
} // namespace

LuaMetatableFactory& EconomyEventMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::Economy};                  // 0x8a7bd0
    return factory;
}

CEconomyEvent::CEconomyEvent(Unit& unit,float energy,float mass,float seconds,
                             const LuaObject& callback)                       // 0x8a6ad0
    : mUnit(&unit),mCallback(callback) {
    float ticks=seconds*10.f;
    mDuration=ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks):std::numeric_limits<int>::min();
    mRemaining=std::max(1,mDuration);
    if (unit.mSim && unit.mSim->mLua) {
        Initialize(EconomyEventMethods().Get(unit.mSim->mLua));                               // 0x8a7970
    }
    float scale=1.f/float(mRemaining);
    mCost={scale*energy,scale*mass,0};
    auto* economy=unit.mArmy ? unit.mArmy->GetEconomy():nullptr;
    if (!economy) throw std::logic_error("economy event requires unit owner");
    mRequest=std::make_unique<CEconRequest>(*economy,mCost);
    unit.mEconomyEvents.emplace_back(this);
}

namespace {
void Unlink(Unit& unit,CEconomyEvent* event) {
    auto& events=unit.mEconomyEvents;
    auto it=std::find_if(events.begin(),events.end(),[event](auto& p){ return p.Get()==event; });
    if (it!=events.end()) events.erase(it);
}
} // namespace

CEconomyEvent::~CEconomyEvent() {
    if (auto* unit=mUnit.Get()) {
        unit->mUnitVariable.mEconomy[2]={};
        Unlink(*unit,this);
    }
}

std::unique_ptr<CEconomyEvent> DetachEconomyEvent(CEconomyEvent& event) {
    std::unique_ptr<CEconomyEvent> owned;
    if (auto* unit=event.mUnit.Get()) {
        if (unit->mLifecycle) {
            auto& list=unit->mLifecycle->mOwnedEvents;
            auto it=std::find_if(list.begin(),list.end(),[&](auto& p){ return p.get()==&event; });
            if (it!=list.end()) {
                owned=std::move(*it);
                list.erase(it);
            }
        }
        Unlink(*unit,&event);
        unit->mUnitVariable.mEconomy[2]={};
        event.mUnit.Set(nullptr);
    }
    return owned;
}

void RelinkEconomyEvent(Unit& unit,CEconomyEvent& event) {                      // 0x7a3f30
    if (auto* previous=event.mUnit.Get()) {
        if (previous!=&unit) {
            auto owned=DetachEconomyEvent(event);
            if (owned) {
                AdoptEconomyEvent(unit,std::move(owned));
                return;
            }
        } else {
            Unlink(unit,&event);
        }
    }
    event.mUnit.Set(&unit);
    unit.mEconomyEvents.emplace_back(&event);
}

CEconomyEvent& AdoptEconomyEvent(Unit& unit,std::unique_ptr<CEconomyEvent> owned) {
    auto& list=unit.EnsureLifecycle().mOwnedEvents;
    RelinkEconomyEvent(unit,*owned);
    list.push_back(std::move(owned));
    return *list.back();
}

void CEconomyEvent::Tick() {
    auto* unit=mUnit.Get();
    if (!unit) return;
    auto& totals=unit->mUnitVariable.mEconomy;
    if (!mRemaining || !mRequest) {
        totals[2]={};
        return;
    }
    totals[2]=mCost;
    auto available=mRequest->mAvailable;
    if (!(available.mEnergy>=mCost.mEnergy && available.mMass>=mCost.mMass)) return;
    mRequest->mAvailable={};                                                   // 0x8a53a0
    for (int i=0;i<3;++i) totals[1][i]+=available[i];
    --mRemaining;
    if (mCallback.State() && mCallback.Type()!=LUA_TNIL) {
        ScopedWeakPtr<CEconomyEvent> alive(this);
        auto callback=mCallback;
        auto table=unit->GetLuaObject();
        Progress(callback,table,1.f-float(mRemaining)/float(mDuration));
        if (!alive.Get()) return;
    }
    if (!mRemaining) {
        mRequest.reset();                                                     // 0x6f4150
        Set(true);
    }
}

void TickUnitEconomyEvents(Unit& unit) {
    // The callback can destroy an event or start another. A weak snapshot
    // lets the original order survive removal without retaining the tasks.
    auto events=unit.mEconomyEvents;
    for (auto& event:events) {
        if (auto* p=event.Get(); p && p->mUnit.Get()==&unit) p->Tick();
    }
}
} // namespace Moho
