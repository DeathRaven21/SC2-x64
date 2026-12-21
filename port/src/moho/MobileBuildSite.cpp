#include "MobileBuildSite.h"
#include "BuildOccupancy.h"
#include "DrawBounds.h"
#include "EntityRuntime.h"
#include "GameRules.h"
#include "PointBoxDistance.h"
#include "Prop.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
draw::Box3f PropBox(const MobileBuildSite& site) {
    auto& p=site.position;
    auto area=site.blueprint.mFootprint.Bounds(SCoordsVec2{p.x,p.z});
    auto axes=draw::RotationAxes({0,0,0,1});
    return draw::LoadBox({(area.x0+area.x1)*.5f,p.y,(area.y0+area.y1)*.5f},axes.row,
                         {(area.x1-area.x0)*.5f,1000,(area.y1-area.y0)*.5f});
}

bool MatchesBuildId(const LuaObject& value,const RUnitBlueprint& blueprint) {
    if (value.Type()!=LUA_TSTRING || !value.Push()) return false;
    auto* L=value.State();
    auto* name=lua_tostring(L,-1);
    bool match=false;
    for (auto& id:blueprint.mEconomy.mRebuildBonusIds)
        if (!_stricmp(name,id.c_str())) { match=true;break; }
    lua_pop(L,1);
    return match;
}

float Number(const LuaObject& value) {
    if (!value.Push()) return 0;
    auto* L=value.State();
    float n=lua_tonumber(L,-1);
    lua_pop(L,1);
    return n;
}
} // namespace

Unit* MobileBuildSite::InProgress() const {
    auto& fp=blueprint.mFootprint;
    gpg::fastvector_n<SpatialHit,10> hits;
    builder.mSim->mOccupancy->QuerySphere({position,float(std::max(fp.mSizeX,fp.mSizeZ))},0x100,hits);
    for (auto& hit:hits) {
        auto* u=hit.entity ? hit.entity->AsUnit():nullptr;
        if (!u || u->IsDead() || !u->IsBeingBuilt()) continue;
        auto& p=u->GetPosition();
        float x=p.x-position.x,z=p.z-position.z;
        if (draw::Sqrt(z*z+x*x)<=0 && u->GetUnitBlueprint() &&
            !_stricmp(u->GetUnitBlueprint()->mBlueprintId.c_str(),blueprint.mBlueprintId.c_str())) return u;
    }
    return nullptr;
}

void MobileBuildSite::RemoveWreckage(ScopedWeakPtr<Entity>& retained,float& bonus) const {
    auto& sim=*builder.mSim;
    auto& reclaimable=sim.mRules->LookupCategory("RECLAIMABLE").mSet;
    gpg::fastvector_n<SpatialHit,10> hits;
    sim.mOccupancy->QueryOrientedBox(PropBox(*this),0x200,hits);
    for (auto& hit:hits) {
        auto* p=hit.entity ? hit.entity->AsProp():nullptr;
        if (!p || !p->mConstant.mBlueprint ||
            !reclaimable.Contains(p->mConstant.mBlueprint->mBlueprintOrdinal)) continue;
        auto associated=p->Get("AssociatedBP");
        if (!retained.Get() && MatchesBuildId(associated,blueprint)) {
            auto& at=p->mVariable.mTransform28.position;
            float dx=position.x-at.x,dz=position.z-at.z;
            if (dz*dz+dx*dx<1.e-6f) {
                std::vector<LuaObject> results;
                if (builder.Call("GetRebuildBonus",results,blueprint.GetLuaObject(sim.mLua)) &&
                    results.size()==1) {
                    bonus=Number(results.front())*p->mVariable.mUnknown64;
                    retained.Set(p);
                    continue;
                }
            }
        }
        MarkDestroyed(*p);
    }
}

void MobileBuildSite::KillObstacles() const {
    auto& sim=*builder.mSim;
    auto& reclaimable=sim.mRules->LookupCategory("RECLAIMABLE").mSet;
    auto& protectedProps=sim.mRules->LookupCategory("INVULNERABLE").mSet;
    gpg::fastvector_n<SpatialHit,10> hits;
    sim.mOccupancy->QueryOrientedBox(PropBox(*this),0x200,hits);
    for (auto& hit:hits) {
        auto* p=hit.entity ? hit.entity->AsProp():nullptr;
        if (!p || !p->mConstant.mBlueprint) continue;
        unsigned ordinal=p->mConstant.mBlueprint->mBlueprintOrdinal;
        if (!reclaimable.Contains(ordinal) && !protectedProps.Contains(ordinal)) p->Kill(&builder,"",0);
    }
}
} // namespace Moho
