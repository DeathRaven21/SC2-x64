#include "AiBrainLuaInternal.h"
#include "AiReconDB.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CategoryLua.h"
#include "LuaDiagnostic.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "NavigationGoal.h"
#include "ReconBlip.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using V=gpg::Vector3;
float Value(const RUnitBlueprint& bp) {
    return bp.mEconomy.mMassValue+bp.mEconomy.mEnergyValue;
}
float TotalValue(const CommandUnits& set,bool armedOnly) {
    float sum=0;
    for (auto* entity:set.mMembers) {
        auto* bp=static_cast<Unit*>(entity)->GetUnitBlueprint();
        if (bp && (!armedOnly || !bp->mResolvedWeapons.empty())) sum+=Value(*bp);
    }
    return sum;
}

float EndDistance(V a,V b) {
    float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
    return x*x+z*z+y*y;
}
float TieDistance(V a,V b) {
    float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;
    return x*x+y*y+z*z;
}

LuaObject LoadFilter(Sim* sim,const char* module,const char* name) {
    auto* L=sim ? sim->mLua:nullptr;
    if (!L) throw LuaRuntimeError("attack vector filter has no simulation state");
    auto ref=LuaImport(L,module);
    if (!ref.Push()) throw LuaRuntimeError("attack vector filter import failed");
    LuaObject table(L,-1);
    lua_pop(L,1);
    if (!LuaIsTable(table)) throw LuaRuntimeError("attack vector filter module is not a table");
    return LuaRawField(table,name);
}
bool Accept(LuaObject filter,V from,V to) {                                     // 0x638400
    auto* L=filter.State();
    if (!L || !filter.Push()) throw LuaRuntimeError("attack vector filter missing");
    struct Restore {
        lua_State* L;
        int top;
        ~Restore() { lua_settop(L,top); }
    } restore{L,lua_gettop(L)-1};
    lua_pushnumber(L,from.x);
    lua_pushnumber(L,from.z);
    lua_pushnumber(L,to.x);
    lua_pushnumber(L,to.z);
    if (lua_pcall(L,4,1,0)!=0) {
        const auto* message=lua_tostring(L,-1);
        throw LuaRuntimeError(message ? message:"");
    }
    return lua_toboolean(L,-1)!=0;
}
} // namespace

bool CSquad::CanReach(const V& point) const {
    for (auto* entity:mMembers) {
        auto* u=static_cast<Unit*>(entity);
        if (!u || u->IsDead()) continue;
        int required=0;
        switch (u->mUnitVariable.mMovement) {
        case RULEUMT_Land: case RULEUMT_Biped: required=LAYER_Land; break;
        case RULEUMT_Water: case RULEUMT_SurfacingSub: required=LAYER_Water; break;
        case RULEUMT_Amphibious: case RULEUMT_Hover: case RULEUMT_Jump:
        case RULEUMT_AmphibiousFloating: break;
        default: continue;
        }
        auto* fp=u->GetFootprint();
        if (!fp || !mSim || !mSim->mOccupancy) return false;
        auto cell=FootprintCell(*fp,point);
        int layers=mSim->mOccupancy->PathLayers(cell,*fp,u->mVariable.mLayer);
        if (required ? !(layers&required) : !layers) return false;
    }
    return true;
}

Unit* CAiBrain::FindAttackUnit(ECompareType how,EAlliance alliance,
        const EntityCategory& category,const V& origin) const {
    if (!mArmy) return nullptr;
    UnitSet units;
    if (alliance==ALLIANCE_Ally) units=mArmy->CollectUnits(category);
    if (auto* recon=mArmy->GetRecon()) {
        for (auto* blip:recon->Blips()) {
            auto* u=blip ? blip->mSource.Get():nullptr;
            if (u && (!u->IsDead() || u->HasState(51))) units.Insert(u);
        }
    }
    Unit* best=nullptr;
    float score=-1;
    for (auto* entity:units.mMembers) {
        auto* unit=static_cast<Unit*>(entity);
        if (mArmy->AllianceTo(unit->mArmy)!=alliance) continue;
        auto* bp=unit->GetUnitBlueprint();
        // 0x62dc0b excludes set bits. The area searches include them.
        if (!bp || category.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) continue;
        float value;
        switch (how) {
        case COMPARE_Closest: case COMPARE_Furthest: {
            auto& p=unit->GetPosition();
            float x=p.x-origin.x,y=p.y-origin.y,z=p.z-origin.z;
            value=z*z+y*y+x*x;
            break;
        }
        case COMPARE_HighestValue:
            value=Value(*bp);
            break;
        case COMPARE_LeastDefended: {
            auto* brain=unit->mArmy ? unit->mArmy->GetBrain():nullptr;
            if (!brain) continue;
            auto* fp=unit->GetFootprint();
            float radius=float(std::max(fp->mSizeX,fp->mSizeZ))*10;
            auto defending=brain->GetUnitsAroundPoint(category,unit->GetPosition(),radius,ALLIANCE_Ally);
            value=TotalValue(defending,true);
            break;
        }
        default: continue;
        }
        bool lower=how==COMPARE_Closest || how==COMPARE_LeastDefended;
        if (score<0 || (lower ? value<score:value>score)) {
            best=unit;
            score=value;
        }
    }
    return best;
}

PointVector CAiBrain::PickBestAttackVector(CPlatoon& group,ESquadClass role,
        EAlliance alliance,ECompareType how,const EntityCategory& category,
        const char* module,const char* name) const {
    auto* squad=group.GetSquad(role);
    if (!mCurrentEnemy || !squad || !squad->Size()) return {};
    // Import and callbacks can run script that disbands this platoon or
    // rebuilds the list of attack vectors. Keep a snapshot across callbacks.
    ScopedWeakPtr<CScriptObject> alive(&group);
    LuaObject filter;
    if (name) filter=LoadFilter(mSim,module,name);
    if (!alive.Get() || group.GetSquad(role)!=squad) return {};
    V origin=squad->Position();
    PointVector result{};
    float score=-1;
    std::vector<PointVector> copy;
    if (name) copy=mAttackVectors;
    for (const auto& candidate:(name ? copy:mAttackVectors)) {
        auto p=candidate.position,v=candidate.velocity;
        V end{p.x+v.x,p.y+v.y,p.z+v.z};
        if (!squad->CanReach(end)) continue;
        if (name) {
            bool keep=Accept(filter,origin,end);
            if (!alive.Get() || group.GetSquad(role)!=squad) return {};
            if (!keep) continue;
        }
        float value;
        bool choose;
        switch (how) {
        case COMPARE_Closest: case COMPARE_Furthest: {
            if (category.mSet.mWords.size()==0) value=EndDistance(end,origin);
            else {
                auto* unit=FindAttackUnit(how,alliance,category,origin);
                value=unit ? EndDistance(end,unit->GetPosition())
                           : std::numeric_limits<float>::infinity();          // 0x106cc00
            }
            choose=score<0 || (how==COMPARE_Closest ? value<score:value>score);
            break;
        }
        case COMPARE_HighestValue: {
            value=TotalValue(GetUnitsAroundPoint(category,end,32,alliance),false);
            // The old distance uses the winning start point. A new
            // candidate is compared using its end point.
            choose=(value>=score || score<0)
                && (value!=score || TieDistance(end,origin)<TieDistance(result.position,origin));
            break;
        }
        case COMPARE_LeastDefended: {
            auto nearby=GetUnitsAroundPoint(category,end,32,alliance);
            value=float(nearby.mMembers.size());
            choose=score<0 || ((value<score || score==0) && value>0);
            break;
        }
        default: continue;
        }
        if (choose) {
            result=PointVector::Load(candidate);                              // 0x62ee80
            score=value;
        }
    }
    if ((how==COMPARE_HighestValue || how==COMPARE_LeastDefended) && score==0)
        return PickBestAttackVector(group,role,alliance,COMPARE_Closest,category,module,name);
    return result;
}

namespace ai_lua {
namespace {
int PickBestAttackVector(lua_State* L,CAiBrain& brain,AiBrainLuaHost&) {
    auto* group=CPlatoon::Require(L,2);
    ESquadClass role{};
    EAlliance alliance{};
    ECompareType how{};
    LuaSetEnum(L,gpg::REF_MakeDynamic(&role),String(L,3));
    LuaSetEnum(L,gpg::REF_MakeDynamic(&alliance),String(L,4));
    LuaSetEnum(L,gpg::REF_MakeDynamic(&how),String(L,5));
    const auto& category=AsEntityCategory(LuaObject(L,6));
    bool filter=lua_gettop(L)==8;
    auto result=brain.PickBestAttackVector(*group,role,alliance,how,category,
        filter ? lua_tostring(L,7):nullptr,filter ? lua_tostring(L,8):nullptr);
    if (!draw::CompareVectorBytes(result.position,{})) lua_pushnil(L);
    else Push(L,SCR_PointVectorObject(L,result));
    return 1;
}
} // namespace

const LuaBinding pickAttack[]{
    {"PickBestAttackVector","CAiBrain:PickBestAttackVector()",Method<PickBestAttackVector>}
};
} // namespace ai_lua
} // namespace Moho
