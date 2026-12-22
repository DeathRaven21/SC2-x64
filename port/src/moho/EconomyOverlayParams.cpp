#include "EconomyOverlayParams.h"
#include "BatchCache.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "ScriptColor.h"
extern "C" {
#include <lua.h>
}

namespace Moho::draw {
void EconomyOverlayParams::Load(lua_State* state,BatchTextureCache& textures) {
    if (!state) return;
    auto module=LuaImport(state,"/lua/ui/game/econoverlayparams.lua");
    if (!module.Push()) return;
    LuaObject environment(state,-1);
    lua_pop(state,1);
    if (LuaIsNil(environment)) return;
    auto table=LuaRawField(environment,"EconOverlayParams");
    if (!LuaIsTable(table)) return;
    auto field=[&](const char* key,auto assign) {
        auto value=LuaRawField(table,key);
        if (!LuaIsNil(value)) assign(value);
    };
    auto text=[&](const LuaObject& value) {
        value.Push();
        const char* str=lua_tostring(state,-1);
        std::string result=str ? str:"";
        lua_pop(state,1);
        return result;
    };
    auto number=[&](const LuaObject& value) {
        value.Push();
        auto result=lua_tonumber(state,-1);
        lua_pop(state,1);
        return result;
    };
    field("positiveColor",[&](auto& v) { positiveColor=SCR_Color(v); });
    field("negativeColor",[&](auto& v) { negativeColor=SCR_Color(v); });
    field("leftTexture",[&](auto& v) { left=textures.File(text(v).c_str(),1); });
    field("midTexture",[&](auto& v) { mid=textures.File(text(v).c_str(),1); });
    field("rightTexture",[&](auto& v) { right=textures.File(text(v).c_str(),1); });
    field("fontName",[&](auto& v) { fontName=text(v); });
    field("fontSize",[&](auto& v) {
        auto n=number(v);
        fontSize=n>=-0x1p63 && n<0x1p63 ? std::int32_t(std::int64_t(n)):0;
    });
    field("energyTopOffset",[&](auto& v) { energyTopOffset=number(v); });
    field("massTopOffset",[&](auto& v) { massTopOffset=number(v); });
}
} // namespace Moho::draw
