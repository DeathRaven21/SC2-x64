#include "PhysicsCommands.h"
#include "Sim.h"
#include "SimConsole.h"
#include <cstdio>
extern "C" {
#include <lauxlib.h>
}

namespace Moho {
namespace {
enum class Property { Gravity,Water,Air };
struct Setting {
    const char *query,*changed,*usage;
};

template<Property kind> float& Field(Sim& sim) {
    auto& constants=*sim.mPhysConstants;
    if constexpr (kind==Property::Gravity) return constants.mGravity.y;
    if constexpr (kind==Property::Water) return constants.mWaterDensity;
    return constants.mAirDensity;
}

template<Property kind> float Convert(float value) {
    return kind==Property::Gravity ? -value:value;
}

template<Property kind> void Change(Sim& sim,const ConsoleArgs& args,SimCommandArgs) {
    // Gravity performs this check again inside the callback at 0x788b64.
    // Both checks contribute to the simulation digest.
    if constexpr (kind==Property::Gravity) if (!SIM_CheckCheats(sim)) return;
    static constexpr Setting settings[]={
        {"Gravity is %.2f ogrids/(second^2) down.",
         "Changing gravity to %.2f ogrids/(second^2) down.",
         " where new-value is in ogrids/(second^2)"},
        {"Water density is %.3f tons/m^3.","Changing water density to %.3f tons/m^3.",
         " where new-value is in tons/m^3"},
        {"Air density is %.3f tons/m^3.","Changing air density to %.3f tons/m^3.",
         " where new-value is in tons/m^3"}
    };
    auto& text=settings[unsigned(kind)];
    auto& value=Field<kind>(sim);
    if (args.size()==1) {
        SIM_Message(sim,text.query,double(Convert<kind>(value)));
    } else if (args.size()==2) {
        float input;
        if (std::sscanf(args[1].c_str(),"%f",&input)==1) {
            value=Convert<kind>(input);
            SIM_Message(sim,text.changed,double(Convert<kind>(value)));
        } else SIM_Message(sim,"Invalid number: %s",args[1].c_str());
    } else {
        // The original omits the vararg for %s. Supply the actual command
        // name instead of dereferencing an unrelated stack value.
        SIM_Message(sim,"usage: %s [new-value]",args.empty()?"":args[0].c_str());
        SIM_Message(sim,"%s",text.usage);
    }
}

template<Property kind> int Set(lua_State* L) {
    auto& sim=*static_cast<Sim*>(LuaBindingContext(L));
    if (!sim.mPhysConstants) return luaL_error(L,"Physics settings are unavailable before SetupSession");
    Field<kind>(sim)=Convert<kind>(LuaArgument(L,1).ToNumber());
    return 0;
}

constexpr LuaBinding methods[]={
    {"PhysicsSetGravity","Sets the current gravity.  Units are in ogrids/(second^2)",Set<Property::Gravity>},
    {"PhysicsSetWaterDensity","Sets the current water density.  Units are tons/m^3",Set<Property::Water>},
    {"PhysicsSetAirDensity","Sets the current air density.  Units are tons/m^3",Set<Property::Air>}
};
} // namespace

void PHYS_RegisterCommands() {
    static CSimConFunc gravity("sim_Gravity",false,Change<Property::Gravity>);   // 0x788b50
    static CSimConFunc water("sim_WaterDensity",false,Change<Property::Water>);  // 0x788d70
    static CSimConFunc air("sim_AirDensity",false,Change<Property::Air>);        // 0x788f60
}

PhysicsLuaBindings::PhysicsLuaBindings(LuaInitGroups& groups,Sim& sim)
    : gravity(groups.sim,methods[0],"<global>",nullptr,&sim),
      waterDensity(groups.sim,methods[1],"<global>",nullptr,&sim),
      airDensity(groups.sim,methods[2],"<global>",nullptr,&sim) {}
} // namespace Moho
