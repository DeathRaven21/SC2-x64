#include "HoverInfo.h"
#include "ConstructionCatalog.h"
#include "Localization.h"
#include "LuaTable.h"
#include "UserUnit.h"
#include "UnitBlueprint.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
template<class... Args>
std::string Format(const char* fmt,Args... args) {
    char s[128];
    std::snprintf(s,sizeof s,fmt,args...);
    return s;
}

bool Cargo(const RUnitBlueprint& bp) {                                         // 0xc1bdf0
    using construction::Category;
    return Category(bp,"TRANSPORTATION") || Category(bp,"CARRIER") ||
           Category(bp,"NAVALCARRIER") || Category(bp,"UNITLAUNCHER");
}

int Layout(bool shield,bool resources,bool veteran) {                         // 0xc1c250
    if (shield && veteran) return resources?4:5;
    if (shield || veteran) return resources?3:1;
    return resources?2:6;
}

void Experience(HoverInfo& out,const LuaObject& module,const std::string& type,
                unsigned points) {                                             // 0xc1c000
    std::vector<unsigned> levels;
    auto table=LuaRawField(module,"Experience");
    auto spec=LuaRawField(table,type.c_str());
    auto values=LuaRawField(spec,"ExperienceToLevel");
    if (LuaIsTable(values)) {
        for (LuaTableIterator i(values);i;++i) {
            if (!i.Value().Push()) continue;
            auto* L=i.Value().State();
            levels.push_back(unsigned(lua_tointeger(L,-1)));
            lua_pop(L,1);
        }
    }
    std::sort(levels.begin(),levels.end());                                    // 0xc1c440
    unsigned lo=0,hi=0;
    for (auto level:levels) {
        hi=level;
        if (points<level) break;
        lo=level;
        ++out.rank;
    }
    out.rankFill=hi>lo?float(double(points-lo)/(hi-lo)):1.f;
    if (points<=hi) out.rankText=Format("%d/%d",int(points),int(hi));
}
} // namespace

HoverInfo HoverInfo::Describe(const UserUnit* unit,bool thumbnail,bool owned,
                              const LuaObject& experience,
                              const std::vector<const UserUnit*>& cargo) {    // PC branch of 0xc1ae20
    HoverInfo info;
    if (!unit || !(unit->mFlags698&0x1c)) return info;
    auto* bp=unit->mBlueprint?unit->mBlueprint->AsUnit():nullptr;
    if (!bp || bp->mDisplay.mHideHoverBox) return info;
    const auto& data=unit->mUnitVariable;
    const auto& custom=data.mUnknown78[0];                                      // 0xab5250
    auto local=[&](const std::string& s) {
        return s.empty() || !experience.State()?s:LOC(experience.State(),s.c_str());
    };
    info.title=custom.empty()?local(bp->mDisplay.mDisplayName):custom;
    info.description=local(bp->mDescription);
    info.icon="/textures/ui/common/icons/hud/units/"+bp->mBlueprintId+".dds";
    info.health=!thumbnail;
    if (info.health) {
        info.healthText=Format("%0.0f/%0.0f",unit->mHealth,unit->mMaxHealth);
        if (unit->mMaxHealth>0)
            info.healthFill=std::clamp(unit->mHealth/unit->mMaxHealth,0.f,1.f);
    }

    // The selection strip uses the compact panel even on a friendly unit.
    if (thumbnail || !owned) {
        info.group=6;
        return info;
    }
    auto shield=data.mUnknown2C[1],maximum=data.mUnknown2C[2];                   // 0xab52d0, 0xab52e0
    const auto& attributes=data.mAttributes;
    const auto& rates=attributes.mValues;
    auto transport=Cargo(*bp);
    info.resources=rates[11]!=0 || rates[12]!=0 || rates[13]!=0 || transport;
    info.shield=std::fabs(maximum)>=1.e-6f;
    info.veterancy=!bp->mGeneral.mExperienceTable.empty();
    info.group=Layout(info.shield,info.resources,info.veterancy);

    if (info.veterancy)
        Experience(info,experience,bp->mGeneral.mExperienceTable,data.mUnknown18); // 0xab5240
    if (info.shield) {
        info.shieldText=Format("%0.0f/%0.0f",shield,maximum);
        info.shieldFill=std::clamp(shield/maximum,0.f,1.f);
    }
    if (info.resources) {
        info.mass=Format("%0.1f",rates[12]);
        info.energy=Format("%0.1f",rates[11]);
        info.research=Format("%0.1f",double(rates[13])*60.);
        int used=0,capacity=0;
        if (transport) {
            for (auto* child:cargo) {
                if (!child || child->mDead || child->mBeingBuilt || !child->mBlueprint) continue;
                auto* load=child->mBlueprint->AsUnit();
                if (load) used+=std::max(1,load->mTransport.mStorageSize);
            }
            capacity=construction::Category(*bp,"UNITLAUNCHER")?21:attributes.mUnknownA4;
        }
        info.count=Format("%d/%d",used,capacity);
    }
    return info;
}
} // namespace Moho::ui
