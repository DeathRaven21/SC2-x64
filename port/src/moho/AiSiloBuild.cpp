#include "AiSiloBuild.h"
#include "AiAttacker.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
constexpr long long building=1ll<<UNITSTATE_SiloBuildingAmmo;

// 0x68ed60, 0x68f370. Pass the attached Lua table from UnitWeapon's
// CScriptObject subobject. The outer handler discards Lua runtime errors.
void SiloEvent(Unit& unit,const char* method,UnitWeapon* weapon) {
    ScopedWeakPtr<CScriptObject> alive(&unit);
    auto callback=unit.Get(method);
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && unit.Table().Push()) {
        if (!weapon || weapon->Table().State()!=L || !weapon->Table().Push()) lua_pushnil(L);
        lua_pcall(L,2,0,0);
    }
    lua_settop(L,top);
}
} // namespace

std::unique_ptr<IAiSiloBuild> CreateAiSiloBuild(Unit& unit) {
    return std::make_unique<CAiSiloBuildImpl>(unit);
}

CAiSiloBuildImpl::CAiSiloBuildImpl(Unit& unit) : mUnit(&unit) {
    unit.mUnitVariable.mUnknown2C[3]=0;
    RefreshWeapons();
}

void CAiSiloBuildImpl::RefreshWeapons() {
    for (int slot=0;slot!=3;++slot) {
        auto& entry=mInfo[slot];
        entry={};
        auto* attack=mUnit->mAttacker;
        if (!attack) continue;
        for (unsigned n=0;n<attack->WeaponCount();++n) {
            auto* weapon=attack->WeaponAt(n);
            auto& bp=*weapon->mBlueprint;
            if (!bp.mRequiresAmmo) continue;
            if (slot==0 ? bp.mNukeWeapon || bp.mAntiNukeWeapon :
                slot==1 ? !bp.mAntiNukeWeapon : !bp.mNukeWeapon) continue;
            // The last match wins. A dual-flagged weapon occupies both slots.
            entry.weapon=weapon;
            entry.capacity=bp.mAmmo.mMaxStorage;
            entry.ammo=std::min(bp.mAmmo.mInitialStored,entry.capacity);
        }
    }
    mUnit->mUnknown9B2=true;
}

bool CAiSiloBuildImpl::IsBuilding(int slot) const {
    return !mQueue.empty() && mQueue.front()==slot;
}

bool CAiSiloBuildImpl::Full(int slot) {
    int total=int(unsigned(Ammo(slot))+unsigned(Queued(slot)));
    return total>=Capacity(slot);
}

int CAiSiloBuildImpl::Queued(int slot) const {
    return int(std::count(mQueue.begin(),mQueue.end(),ESiloType(slot)));
}

void CAiSiloBuildImpl::ChangeAmmo(int slot,int delta) {
    auto& count=mInfo.at(slot).ammo;
    count=int(unsigned(count)+unsigned(delta));
    mUnit->mUnknown9B2=true;
}

bool CAiSiloBuildImpl::Build(int slot) {
    auto* weapon=Weapon(slot);
    if (!weapon || !weapon->mEnabled || Full(slot)) return false;
    mUnit->mUnknown9B2=true;
    mQueue.push_back(ESiloType(slot));
    return true;
}

void CAiSiloBuildImpl::Cancel() {
    auto& state=mUnit->mUnitVariable;
    if (state.mFlags68[0]) {
        state.mFlags68[0]=false;
        mUnit->mVariable.mUnknown116=true;
    }
    mUnit->mUnknown9B2=true;
    if (mStage==SiloStart || mStage==SiloBuilding) state.mEconomy[2]={};
    state.mUnknown20&=~building;
    state.mUnknown2C[3]=0;
    mStage=SiloIdle;
    mQueue.clear();
}

const RWeaponBlueprint* CAiSiloBuildImpl::WeaponBlueprint(int slot) {
    auto* weapon=Weapon(slot);
    return weapon ? weapon->mBlueprint : nullptr;
}

void CAiSiloBuildImpl::Tick() {
    auto& state=mUnit->mUnitVariable;
    if (mUnit->IsBeingBuilt() || mUnit->IsDead() || mUnit->IsDestroyed() || state.mFlags68[3]) return;
    auto& progress=state.mUnknown2C[3];
    switch (mStage) {
    case SiloIdle:
        if (!mQueue.empty()) mStage=SiloStart;
        else if (state.mFlags68[0]) {
            for (int slot=0;slot!=3;++slot) if (Build(slot)) break;
        }
        return;
    case SiloStart: {
        auto* weapon=Weapon(mQueue.front());
        if (!weapon || !weapon->mProjectile) break;
        if (!weapon->mBlueprint) return;
        mIncrement=(1.f/weapon->mBlueprint->mAmmo.mBuildTime)*.1f;
        mStage=SiloBuilding;
        state.mUnknown20|=building;
        SiloEvent(*mUnit,"OnSiloBuildStart",weapon);
        return;
    }
    case SiloBuilding: {
        float next=mIncrement+progress;
        if (!(next<1.f)) next=1.f;
        progress=next<0 ? 0.f : next;
        if (progress==1.f) mStage=SiloComplete;
        return;
    }
    case SiloComplete: {
        state.mUnknown20&=~building;
        progress=0;
        int slot=mQueue.front();
        auto* weapon=Weapon(slot);
        if (weapon) {
            SiloEvent(*mUnit,"OnSiloBuildEnd",weapon);
            SiloEvent(*mUnit,"OnNukeArmed",weapon);
        }
        ChangeAmmo(slot,1);
        break;
    }
    default:
        return;
    }
    if (!mQueue.empty()) mQueue.pop_front();
    mStage=SiloIdle;
}
} // namespace Moho
