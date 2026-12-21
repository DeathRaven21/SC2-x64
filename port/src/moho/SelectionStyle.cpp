#include "SelectionStyle.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho::draw {
bool SelectionStyle::Load(lua_State* L) {
    const auto module=LuaImport(L,"/lua/common/renderselectparams.lua");
    struct Restore {
        lua_State* L;
        int top;
        ~Restore() { lua_settop(L,top); }
    } restore{L,lua_gettop(L)};
    if (!module.Push() || !lua_istable(L,-1)) return false;
    lua_pushliteral(L,"RenderSelectParams");
    lua_rawget(L,-2);
    if (!lua_istable(L,-1)) return false;
    auto read=[&](const char* key,auto assign) {
        lua_pushstring(L,key);
        lua_rawget(L,-2);
        if (!lua_isnil(L,-1)) assign();
        lua_pop(L,1);
    };
    auto number=[&](const char* key,float& out) {
        read(key,[&] { out=float(lua_tonumber(L,-1)); });
    };
    number("ren_SelectionSizeFudge",params.sizeFudge);
    number("ren_SelectionHeightFudge",params.heightFudge);
    number("ren_UnitSelectionScale",params.unitScale);
    read("ren_SelectColor",[&] {
        const float v=float(lua_tonumber(L,-1));
        params.color=v>=-0x1p63f && v<0x1p63f ? std::uint32_t(std::int64_t(v)) : 0;
    });
    number("ren_SelectBracketMinPixelSize",params.minPixels);
    number("ren_SelectBracketSize",params.bracketSize);
    read("ren_CircularSelectionBrackets",[&] { params.circular=lua_toboolean(L,-1)!=0; });
    number("ren_SelectBracketRotateSpeed",params.rotateSpeed);
    read("ren_SelectionTechnique",[&] {
        if (auto* name=lua_tostring(L,-1)) technique=name;
    });
    number("ren_HighlightScaleMultiplier",params.highlightScale);
    read("ren_RenderExtraHighlightSelection",[&] { params.extraHighlight=lua_toboolean(L,-1)!=0; });
    return true;
}
} // namespace Moho::draw