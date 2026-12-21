#include "AiBrainLuaInternal.h"
#include "BuildOccupancy.h"
#include "CommandPath.h"
#include "CUnitCommand.h"
#include "GameRules.h"
#include "NavigationGoal.h"
#include "SimResources.h"
#include "STIMap.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "gpg/RectOps.h"
#include <algorithm>
#include <climits>

namespace Moho {
namespace {
int Truncate(float x) { return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN; }
bool Gone(const Unit* u) { return !u || (u->IsDead() && !u->HasState(51)); }

gpg::Rect2f ReservedArea(const CUnitCommand& command) {
    auto* bp=command.mConstant.mBlueprint;
    if (!bp) return {};
    auto center=command.mTarget.Position(false);
    SCoordsVec2 point{center.x,center.z};
    if (auto* unit=bp->AsUnit()) return unit->SkirtBounds(point);
    const auto& fp=bp->mFootprint;
    auto origin=SOCellPos::FromCenter(point,fp.mSizeX,fp.mSizeZ);
    float x=float(origin.x),z=float(origin.z);
    return {x,z,x+bp->mSizeX,z+bp->mSizeZ};
}

bool HasStructure(const CAiBrain& brain,const gpg::Vector3& center,float radius,EAlliance side) {
    auto& structures=brain.mSim->mRules->LookupCategory("STRUCTURE");
    auto group=brain.GetUnitsAroundPoint(structures,center,radius,side);
    return group.mMembers.size()!=0;
}
} // namespace

void CAiBrain::ReserveBuild(Unit* unit,CUnitCommand* command,Vector2i cell) {
    SBuildReserveInfo info;
    info.mUnit.Set(unit);
    info.mCommand.Set(command);
    mBuildSites[cell]=info;
}

bool CAiBrain::CanBuildStructureAt(const gpg::Vector3& center,const RUnitBlueprint& bp,
        EAlliance ignore,int margin,const CommandLine* args) {
    if (!mSim || !mSim->mOccupancy || !mSim->mResources) return false;
    auto& grid=*mSim->mOccupancy;
    auto& resources=*mSim->mResources;
    SCoordsVec2 point{center.x,center.z};
    BuildSite site{};
    bool clear=grid.CanBuild(bp,bp.mFootprint,point,resources,site,false,args);
    if (!clear && !site.layers) return false;
    auto restriction=bp.mPhysics.mBuildRestriction;
    auto skirt=bp.SkirtBounds(point);
    // Repeat the resource check even when /nomass bypassed the first one.
    switch (restriction) {
    case RULEUBR_None:
        if (resources.Overlaps(RESTYPE_Mass,skirt)) return false;
        break;
    case RULEUBR_OnMassDeposit:
        if (!resources.Fits(RESTYPE_Mass,bp.FootprintBounds(point))) return false;
        break;
    case RULEUBR_OnHydrocarbonDeposit:
        if (!resources.Fits(RESTYPE_Hydrocarbon,bp.FootprintBounds(point))) return false;
        break;
    default: break;
    }
    float pad=float(margin);
    gpg::Rect2f area{skirt.x0-pad,skirt.y0-pad,skirt.x1+pad,skirt.y1+pad};
    if (restriction==RULEUBR_None) {
        gpg::Rect2i costs{Truncate(area.x0),Truncate(area.y0),Truncate(area.x1),Truncate(area.y1)};
        if (!PathClearForBuild(*mSim,costs,(bp.mPhysics.mBuildOnLayerCaps&8)!=0)) return false;
    }
    if (!clear) {
        if (ignore==3 || !mSim->mRules) return false;
        auto radius=std::max(skirt.x1-skirt.x0,skirt.y1-skirt.y0);
        bool blocked=HasStructure(*this,center,radius,ignore==ALLIANCE_Enemy ? ALLIANCE_Ally:ALLIANCE_Enemy);
        if (ignore!=ALLIANCE_Enemy && HasStructure(*this,center,radius,ALLIANCE_Neutral)) return false;
        if (blocked) return false;
    }

    // Broad phase grows by twice the margin. The actual skirt test uses
    // the single margin above and rejects shared edges.
    float extra=float(int(unsigned(margin)*2));
    gpg::AxisAlignedBox bounds{{skirt.x0-extra,-1000,skirt.y0-extra},
                                {skirt.x1+extra,1000,skirt.y1+extra}};
    gpg::fastvector_n<SpatialHit,10> hits;
    grid.QueryUnitBounds(bounds,hits);
    for (auto& hit:hits) {
        auto* u=hit.entity ? hit.entity->AsUnit():nullptr;
        if (Gone(u) || u->IsDestroyed()) continue;
        if (ignore!=3 && mArmy && mArmy->AllianceTo(u->mArmy)==ignore) continue;
        if (!u->HasUnitMotion() && u->GetUnitBlueprint() && gpg::Overlaps(area,UnitSkirtBounds(*u)))
            return false;
    }

    for (auto it=mBuildSites.begin();it!=mBuildSites.end();) {
        auto info=it->second;
        auto* command=info.mCommand.Get();
        if (!command || Gone(info.mUnit.Get())) {
            mBuildSites.erase(it);
            it=mBuildSites.begin();                                          // 0x62f845
            continue;
        }
        if (gpg::Overlaps(area,ReservedArea(*command))) return false;
        ++it;
    }
    return true;
}

namespace ai_lua {
namespace {
int CanBuildStructureAt(lua_State* L,CAiBrain& brain,AiBrainLuaHost& host) {
    auto* rules=brain.mSim ? brain.mSim->mRules:nullptr;
    auto* unit=rules ? rules->FindUnit(RResId(String(L,2))):nullptr;
    auto point=SCR_ReadVector3(LuaObject(L,3));
    bool ok=unit && brain.CanBuildStructureAt(point,*unit,EAlliance(3),0,&host.Arguments());
    lua_pushboolean(L,ok);
    return 1;
}
} // namespace

const LuaBinding placementQuery[]{
    {"CanBuildStructureAt","brain:CanBuildStructureAt(blueprint, location)",Method<CanBuildStructureAt>}
};
} // namespace ai_lua
} // namespace Moho
