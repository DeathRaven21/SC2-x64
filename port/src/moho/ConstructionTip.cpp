#include "ConstructionTip.h"
#include "ConstructionBar.h"
#include "Economy.h"
#include "Localization.h"
#include "UnitBlueprint.h"
#include "UserUnit.h"
#include <cmath>
#include <cstdio>

namespace Moho::ui {
namespace {
// The cost of an add-on is charged only once per eligible building,
// including the time before its queued command has been acknowledged.
float Quantity(const std::vector<UserUnit*>& builders,const RUnitBlueprint& target) {
    if (!construction::Category(target,"UPGRADEMODULE")) return float(builders.size());
    float count=0;
    for (auto* unit:builders) {
        if (!unit || !construction::CanUpgrade(*unit,target.mBlueprintId)) continue;
        bool ordered=false;
        if (unit->mQueue) for (const auto& link:unit->mQueue->Commands()) {
            auto* cmd=link.Get();
            if (cmd && cmd->mConstant.mBlueprint==&target) {
                ordered=true;
                break;
            }
        }
        if (!ordered) ++count;
    }
    return count;
}

std::string Charge(float value,float count,float scale) {
    char s[128];
    // 0xbd8050 and 0xbd8083. The PC game uses single precision for
    // both products, then formats exact halves away from zero.
    const float cost=value*count*scale;
    std::snprintf(s,sizeof s,"%0.0f",std::round(cost));
    return s;
}
} // namespace

ConstructionTip ConstructionTip::Describe(lua_State* L,const std::vector<UserUnit*>& builders,
                                           const RUnitBlueprint& target,const SEconValue& stored) {
    ConstructionTip result;
    if (builders.empty() || !builders.front()) return result;
    const auto& first=*builders.front();
    auto* bp=first.mBlueprint?first.mBlueprint->AsUnit():nullptr;
    if (!bp) return result;
    result.title=LOC(L,target.mDisplay.mDisplayName.c_str());                    // 0xc19470, 0xc193a0
    result.titleOnly=construction::Category(*bp,"TRANSPORTATION");
    if (result.titleOnly) return result;
    result.role=LOC(L,target.mDescription.c_str());                            // 0xc19540

    // 0xbd7ba0. The tooltip counts the whole selection for cost, but
    // a single production cycle for time. Affordability uses unrounded costs.
    float energy=1,mass=1,rate=1,duration=1;
    if (!bp->mBuild.mExcludedBuildModifiers.mSet.Contains(unsigned(target.mBlueprintOrdinal))) {
        const auto& v=first.mUnitVariable.mAttributes.mValues;
        energy=v[21];
        mass=v[22];
        duration=v[23];
        rate=v[14];
    }
    float count=Quantity(builders,target);
    const auto& e=target.mEconomy;
    result.mass=Charge(e.mMassValue,count,mass);
    result.energy=Charge(e.mEnergyValue,count,energy);
    result.shortMass=stored.mMass<e.mMassValue*count*mass;
    result.shortEnergy=stored.mEnergy<e.mEnergyValue*count*energy;
    float scale=std::fabs(rate)<1.e-6f?1.f:1.f/rate;
    float time=e.mBuildTime*scale*duration+.5f;
    float minutes=std::floor(time*(1.f/60));
    float seconds=std::floor(time-minutes*60.f);
    char s[96];
    std::snprintf(s,sizeof s,"%02.0f:%02.0f",minutes,seconds);
    result.time=LOC(L,s);                                                      // 0xc19610
    return result;
}

gpg::Rect2i ConstructionTip::Position(const gpg::Rect2i& slot,const gpg::Rect2i* bar,
                                      const gpg::Rect2i& original) {            // 0xbdba80 -> 0xc192c0
    int w=original.x1-original.x0,h=original.y1-original.y0;
    int x=bar?bar->x0:slot.x0+(slot.x1-slot.x0)/2-w/2-20;
    int y=(bar?bar->y0:slot.y0)-h;
    return {x,y,x+w,y+h};
}
} // namespace Moho::ui
