#include "UnitMeleeLua.h"
#include "AniLuaInternal.h"
#include "CommandBoarding.h"
#include "DrawMath.h"
#include "EntityClass.h"
#include "NavigationGoal.h"
#include "Orientation.h"
#include "Unit.h"
#include "UnitWarp.h"

namespace Moho {
namespace {
using ani_lua::Invoke;

template<bool warp>
int MeleeCell(lua_State* L) {                                                // 0x7d0e20, 0x7d10f0
    auto& self=*Unit::Require(L,1);
    auto& target=*Unit::Require(L,2);
    const auto& footprint=*target.GetFootprint();
    auto cell=FootprintCell(footprint,target.GetPosition());
    bool hull=target.HasUnitMotion() && footprint.MaxDimension()>1;
    bool found=(hull ? FindHullBoardingCell:FindBoardingCell)(self,target,cell);
    if constexpr (!warp) {
        lua_pushboolean(L,found);
        return 1;
    }
    if (found) {
        auto p=self.GetFootprint()->Center(*self.mSim->mMap,cell);
        auto dir=draw::Unit(target.GetPosition()-p);
        WarpUnitToPose(self,{draw::OrientFromDir(dir),p});
    }
    return 0;
}

const LuaBinding methods[]={
    {"HasMeleeSpaceAroundTarget","Unit:HasMeleeSpaceAroundTarget(target)",Invoke<MeleeCell<false>>},
    {"MeleeWarpAdjacentToTarget","Unit:MeleeWarpAdjacentToTarget(target)",Invoke<MeleeCell<true>>},
};
} // namespace

UnitMeleeBindings::UnitMeleeBindings(LuaInitGroups& groups) {
    Unit::RegisterReflection();
    for (auto& m:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,m,"Unit",&UnitMethods()));
}
} // namespace Moho
