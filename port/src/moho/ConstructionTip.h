#pragma once
#include "gpg/Rect.h"
#include <string>
#include <vector>

struct lua_State;
namespace Moho {
class UserUnit;
class RUnitBlueprint;
struct SEconValue;
}

namespace Moho::ui {
struct ConstructionTip {
    std::string title,role,mass,energy,time;
    bool shortMass=false,shortEnergy=false;
    bool titleOnly=false;

    static ConstructionTip Describe(lua_State*,const std::vector<UserUnit*>& builders,
                                    const RUnitBlueprint&,const SEconValue& stored);
    static gpg::Rect2i Position(const gpg::Rect2i& slot,const gpg::Rect2i* bar,
                                const gpg::Rect2i& original);
};
} // namespace Moho::ui
