#include "FootprintBlueprint.h"
#include "LuaBindings.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
// The x86 callback obtains the current rules through TLS. The closure
// borrows the corresponding rules object's footprint list instead.
int SpecFootprints(lua_State* state) {                                        // 0x5acf00, 0x5acf70
    auto& entries=static_cast<SRuleFootprintsBlueprint*>(LuaBindingContext(state))->mFootprints;
    gpg::LogContext context("Initializing footprint groups");
    LuaArgument table(state,1);
    int count=table.Type()==LUA_TTABLE ? int(table.Length()) : 0;
    for (int i=1;i<=count;++i) {
        table.RawGetI(i);
        SNamedFootprint item;
        item.mIndex=int(entries.size());
        lua_getfield(state,-1,"Name");
        const char* name=lua_tostring(state,-1);
        if (name) item.mName=name;
        lua_pop(state,1);
        auto integer=[state](const char* field) {
            lua_getfield(state,-1,field);
            auto value=std::uint8_t(LuaArgument(state,-1).ToInteger());
            lua_pop(state,1);
            return value;
        };
        auto number=[state](const char* field) {
            lua_getfield(state,-1,field);
            auto value=lua_toboolean(state,-1) ? lua_tonumber(state,-1) : 0.f;
            lua_pop(state,1);
            return value;
        };
        item.mSizeX=integer("SizeX");
        item.mSizeZ=integer("SizeZ");
        item.mOccupancyCaps=integer("Caps");
        item.mMinWaterDepth=number("MinWaterDepth");
        item.mMaxWaterDepth=number("MaxWaterDepth");
        item.mMaxSlope=number("MaxSlope");
        item.mFlags=integer("Flags");
        lua_pop(state,1);
        if (std::none_of(entries.begin(),entries.end(),[&](const auto& old) { return item.mName==old.mName; }))
            entries.push_back(std::move(item));
    }
    return 0;
}
}

const LuaBinding& SRuleFootprintsBlueprint::Binding() {                         // 0x5acf10
    static const LuaBinding binding{"SpecFootprints",
        "SpecFootprints { spec } -- define the footprint types for pathfinding",SpecFootprints};
    return binding;
}

const SNamedFootprint* SRuleFootprintsBlueprint::Closest(const SFootprint& query) const { // 0x5b5b30
    const SNamedFootprint* result=nullptr;
    int distance=0x7fff;
    for (const auto& item:mFootprints) {
        if (item.mOccupancyCaps!=query.mOccupancyCaps) continue;
        const int d=std::max(std::abs(item.mSizeX-query.mSizeX),std::abs(item.mSizeZ-query.mSizeZ));
        if (d<distance) {
            distance=d;
            result=&item;
        }
    }
    return result;
}
} // namespace Moho
