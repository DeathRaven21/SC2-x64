#include "UnitConstruction.h"
#include "LuaCallObserver.h"
#include "AiAttacker.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishStrategicManager.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/Str.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
template<class Arguments>
void Notify(Unit& self,const char* method,Arguments args) {
    ScopedWeakPtr<Unit> alive(&self);
    auto callback=self.Get(method);
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && self.Table().Push()) {
        int count=args(L);
        LuaCallback(L,1+count,0,method);
    }
    lua_settop(L,top);
}

void PushUnit(lua_State* L,Unit* other) {
    if (!other || !other->Table().PushArgument(L).State()) lua_pushnil(L);
}

bool CountsAsBuilt(Unit& u) {
    return u.GetUnitBlueprint()->mGeneral.mCapCost>0 || u.HasCategory("COMMAND");
}

void Finished(Unit& u) {
    u.mUnitVariable.mUnknown20&=~(1ll<<UNITSTATE_BeingBuilt);
    u.mVariable.mUnknown114=false;
    ScopedWeakPtr<Unit> alive(&u);
    NotifyBuildUnit(u,"OnStopBeingBuilt",u.mRelatedUnit.Get(),LayerName(u.mVariable.mLayer));
    if (!alive.Get()) return;

    if (CountsAsBuilt(u)) {
        auto* army=u.mArmy;
        army->GetStats()->AddBlueprintStat("Units_Active",u.GetUnitBlueprint(),1);
        army->GetStats()->Add("Units_Active",1);
        army->GetStats()->AddBlueprintStat("Units_History",u.GetUnitBlueprint(),1);
        army->GetStats()->Add("Units_History",1);
        army->GetStats()->Add("Units_MassValue_Built",u.GetUnitBlueprint()->mEconomy.mMassValue);
        army->GetStats()->Add("Units_EnergyValue_Built",u.GetUnitBlueprint()->mEconomy.mEnergyValue);
        army->GetStats()->AddBlueprintStat("Units_BeingBuilt",u.GetUnitBlueprint(),-1);
    }
    if (auto* attacker=u.mAttacker) attacker->SetAttackEnabled(true);
    if (!alive.Get()) return;
    if (auto* brain=u.mArmy->GetBrain();brain && brain->mCommandSpending) {
        auto* manager=u.mArmy->GetBrain()->GetStrategicManager();
        if (manager) {
            manager->UnitCompleted(u);
            if (!alive.Get()) return;
            auto* builder=u.mRelatedUnit.Get();
            if (builder && builder->mSkirmishBase) builder->mSkirmishBase->UnitCompleted(u);
            else if (CountsAsBuilt(u)) {
                auto* current=u.mArmy->GetBrain();
                auto* source=current ? current->GetStrategicManager() : nullptr;
                if (source) {
                    if (auto* base=source->FindBase("INITIAL")) base->UnitCompleted(u);
                }
            }
        }
    }
    if (alive.Get() && !u.mUnitVariable.mAbilities.empty()) u.mVariable.mUnknown116=true;
}
} // namespace

void NotifyBuildUnit(Unit& self,const char* method,Unit* other,const char* text) {
    ScopedWeakPtr<Unit> target(other);
    Notify(self,method,[&](lua_State* L) {
        PushUnit(L,target.Get());
        if (text) lua_pushstring(L,text);
        return text ? 2 : 1;
    });
}

void NotifyBuildProgress(Unit& self,const char* method,Unit* other,float previous,float current) {
    ScopedWeakPtr<Unit> target(other);
    Notify(self,method,[&](lua_State* L) {
        PushUnit(L,target.Get());
        lua_pushnumber(L,previous);
        lua_pushnumber(L,current);
        return 3;
    });
}

const char* Entity::GetBlueprintId() const {
    return mConstant.mBlueprint ? mConstant.mBlueprint->mBlueprintId.c_str() : "";
}

void Unit::SetUpgrade(const std::string& name,bool active) {
    auto lower=gpg::STR_ToLower(name.c_str());
    for (auto& item:mUnitVariable.mUpgrades)
        if (gpg::STR_ToLower(item.mName.c_str())==lower) item.mUnknown00=active;
}

void Unit::AwardExperience(int amount) {
    if (mUnitVariable.mFlags68[6] || GetUnitBlueprint()->mGeneral.mExperienceTable.empty()) return;
    auto& total=mUnitVariable.mUnknown18;
    total+=unsigned(amount);
    // The statistic counts awards, even for a larger or negative amount.
    mArmy->GetStats()->Add("Experience_Earned",1);
    Notify(*this,"OnAwardExperience",[&](lua_State* L) {
        lua_pushnumber(L,float(amount));
        lua_pushnumber(L,float(int(total)));
        return 2;
    });
}

float Unit::Materialize(float amount) {
    unsigned bits;
    std::memcpy(&bits,&amount,4);
    SIM_Log(*mSim,"Unit[0x%08x]->Materialize(%.5f [0x%08x])\n",GetId().value,double(amount),bits);
    if (amount>=0) mLastBuildTick=mSim->mTick;
    if (amount==0) return 0;
    auto& hp=mVariable.mUnknown1C;
    float delta=AdjustProgress(amount);
    // Health uses the requested step, even when progress hit a limit.
    ScopedWeakPtr<Unit> alive(this);
    AdjustHealth(nullptr,hp[1]*amount);
    if (alive.Get() && IsBeingBuilt() && mVariable.mUnknown64==1.f) Finished(*this);
    return delta;
}
} // namespace Moho
