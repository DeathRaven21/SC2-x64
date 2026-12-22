#include "UIRollover.h"
#include "UserWorldView.h"
#include "UserFrame.h"
#include "EntityBlueprint.h"
#include "ScriptColor.h"
#include "StatValues.h"
#include "../gpg/FloatMath.h"
#include "gpg/Str.h"
#include <climits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
int Get(lua_State* L) {
    return static_cast<UIRolloverBindings*>(LuaBindingContext(L))->GetRolloverInfo(L);
}
const LuaBinding binding={"GetRolloverInfo","rolloverInfo GetRolloverInfo()",Get};

void Put(lua_State* L,const char* name,const char* text) {
    lua_pushstring(L,text);
    lua_setfield(L,-2,name);
}
void Put(lua_State* L,const char* name,float n) {
    lua_pushnumber(L,gpg::LoadX87(n));
    lua_setfield(L,-2,name);
}
void Put(lua_State* L,const char* name,int n) { Put(L,name,float(n)); }
void Put(lua_State* L,const char* name,const LuaObject& obj) {
    if (!obj.PushArgument(L).State()) lua_pushnil(L);
    lua_setfield(L,-2,name);
}

int Rate(float n) {
    n*=10.f;
    return n>=-0x1p31f && n<0x1p31f ? int(n):INT_MIN;
}
void Health(lua_State* L,const UserUnit& unit) {
    Put(L,"health",unit.mHealth);
    Put(L,"maxHealth",unit.mMaxHealth);
}
void Details(lua_State* L,const UserUnit& unit) {
    const auto& data=unit.mUnitVariable;
    const bool blip=(unit.mId.value>>28)==3;
    auto* kills=blip?nullptr:unit.GetStat("KILLS");
    Put(L,"kills",kills?StatInteger(*kills):0);
    Put(L,"energyConsumed",blip?-1:Rate(data.mEconomy[1].mEnergy));
    Put(L,"massConsumed",blip?-1:Rate(data.mEconomy[1].mMass));
    Put(L,"energyRequested",blip?0:Rate(data.mEconomy[2].mEnergy));
    Put(L,"massRequested",blip?0:Rate(data.mEconomy[2].mMass));
    Put(L,"energyProduced",blip?-1:Rate(data.mEconomy[0].mEnergy));
    Put(L,"massProduced",blip?-1:Rate(data.mEconomy[0].mMass));
    static constexpr const char* fields[3][3]={
        {"tacticalSiloBuildCount","tacticalSiloStorageCount","tacticalSiloMaxStorageCount"},
        {"antiNukeSiloBuildCount","antiNukeSiloStorageCount","antiNukeSiloMaxStorageCount"},
        {"nukeSiloBuildCount","nukeSiloStorageCount","nukeSiloMaxStorageCount"}
    };
    for (int type=0;type<3;++type) {
        if (blip && type==1) continue;
        for (int field=0;field<3;++field)
            Put(L,fields[type][field],blip?0:data.mUnknown3C[field][type]);
    }
    const auto& values=data.mUnknown2C;
    Put(L,"fuelRatio",blip?-1.f:values[0]);
    float maximum=gpg::LoadX87(values[2]);
    Put(L,"shieldRatio",blip?-1.f:(std::fabs(maximum)<1.e-6f ? 0.f:values[1]/maximum));
    Put(L,"workProgress",blip?-1.f:values[3]);
    if (!blip) {
        Put(L,"userUnit",unit.Table());
        Put(L,"entityId",gpg::STR_Printf("%d",int(unit.mId.value)).c_str());
    }
}

void UnitInfo(lua_State* L,const UserOrderContext& orders,const UserUnit& unit) { // 0xa413a0
    lua_newtable(L);
    auto armyIndex=(unit.mId.value>>20)&255;
    auto* army=orders.player?orders.player->Army(armyIndex):nullptr;
    auto owner=army?int(army->mConstant.mIndex):int(armyIndex);
    auto color=army?army->mVariable.mPlayerColor:0u;
    if (!(unit.mFlags698&16) || !unit.mBlueprint) {
        Put(L,"blueprintId","unknown");
        Put(L,"teamColor",SCR_ColorObject(L,color));
        Put(L,"armyIndex",owner);
        return;
    }
    Put(L,"blueprintId",unit.mBlueprint->mBlueprintId.c_str());
    if (unit.mFlags698&8) Health(L,unit);
    Details(L,unit);
    Put(L,"armyIndex",owner);
    Put(L,"teamColor",SCR_ColorObject(L,color));
    auto& name=unit.mUnitVariable.mUnknown78[0];
    if (!name.empty()) Put(L,"customName",name.c_str());
}

void FocusProp(lua_State* L,const UserOrderContext& orders,const UserEntity& prop) { // 0xa41a40
    lua_newtable(L);
    auto* bp=prop.mBlueprint;
    Put(L,"blueprintId",bp?bp->mBlueprintId.c_str():"unknown");
    float progress=0;
    if (bp && orders.view.frames) {
        const auto& records=orders.view.frames->Entries();
        auto it=records.find(prop.mId.value);
        if (it!=records.end()) progress=it->second.data.mUnknown64;
    }
    Put(L,"fractionComplete",progress);
}
void FocusUnit(lua_State* L,const UserUnit& unit) {                            // 0xa41ab0
    lua_newtable(L);
    auto* bp=unit.mBlueprint;
    if (!bp || !(unit.mFlags698&(bp->Query10()?8u:16u))) {
        Put(L,"blueprintId","unknown");
        return;
    }
    Put(L,"blueprintId",bp->mBlueprintId.c_str());
    Health(L,unit);
}
} // namespace

int UIRolloverBindings::GetRolloverInfo(lua_State* L) const {
    auto target=mCursor.target;
    auto* unit=dynamic_cast<UserUnit*>(target.Get());
    if (!unit || !mCursor.valid) {
        lua_pushnil(L);
        return 1;
    }
    UnitInfo(L,mOrders,*unit);
    auto lookup=[&](unsigned field) -> UserEntity* {
        auto id=unit->mUnitVariable.mUnknownD4[field];
        auto it=mOrders.entities.find(id.value);
        return it==mOrders.entities.end()?nullptr:it->second;
    };
    if (auto* build=lookup(2)) {
        if (auto* focus=dynamic_cast<UserUnit*>(build)) {
            FocusUnit(L,*focus);
            lua_setfield(L,-2,"focus");
        }
    } else if (auto* entity=lookup(0)) {
        if (auto* focus=dynamic_cast<UserUnit*>(entity)) {
            UnitInfo(L,mOrders,*focus);
            lua_setfield(L,-2,unit->HasState(UNITSTATE_Upgrading)?"focusUpgrade":"focus");
        } else if ((unit->mUnitVariable.mUnknownD4[0].value>>28)==2) {
            FocusProp(L,mOrders,*entity);
            lua_setfield(L,-2,"focusProp");
        }
    } else if (auto* guarded=dynamic_cast<UserUnit*>(lookup(1))) {
        UnitInfo(L,mOrders,*guarded);
        lua_setfield(L,-2,"guarded");
    }
    return 1;
}

UIRolloverBindings::UIRolloverBindings(LuaInitGroups& groups,const UserOrderContext& orders,
                                       const WorldCursor& cursor)
    : mOrders(orders),mCursor(cursor),mGet(groups.user,binding,"<global>",nullptr,this) {}
void UIRolloverBindings::Register(lua_State* L) { RegisterLuaBindings(L,&binding,1,this); }

} // namespace Moho
