#include "StrategicIconLoader.h"
#include "BatchCache.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "SerializedEnum.h"
#include "StrategicIcons.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
void ICON_RegisterReflection() {
    static constexpr gpg::REnumValue names[]={                                // 0xa5e470
        {GIT_Land,"GIT_Land"},{GIT_LandHL,"GIT_LandHL"},
        {GIT_Naval,"GIT_Naval"},{GIT_NavalHL,"GIT_NavalHL"},
        {GIT_Air,"GIT_Air"},{GIT_AirHL,"GIT_AirHL"},
        {GIT_Structure,"GIT_Structure"},{GIT_StructureHL,"GIT_StructureHL"}};
    static detail::SerializedEnumInfo type(typeid(EGenericIconType),"EGenericIconType",
        ".?AW4EGenericIconType@Moho@@","GIT_",names,8);
}
namespace draw {
namespace {
LuaObject ImportIcons(lua_State* state,const char* table) {
    auto module=LuaImport(state,"/lua/ui/game/strategicIcons.lua");
    if (!module.Push()) return {};
    LuaObject object(state,-1);
    lua_pop(state,1);
    return LuaRawField(object,table);
}
std::string String(const LuaObject& object) {
    if (!object.Push()) return {};
    auto* L=object.State();
    auto* value=lua_tostring(L,-1);
    std::string text=value ? value : "";
    lua_pop(L,1);
    return text;
}
} // namespace

void LoadGenericIcons(StrategicIconSet& set,BatchTextureCache& cache,lua_State* state) {
    ICON_RegisterReflection();
    auto table=ImportIcons(state,"GenericIcons");
    if (!LuaIsTable(table)) return;
    for (LuaTableIterator it(table);it;++it) {
        EGenericIconType slot{};
        auto ref=gpg::REF_Make(&slot);                                        // 0xa638c0
        auto key=String(it.Key());
        if (!ref.mType->SetLexical(ref,key.c_str()) || unsigned(slot)>=set.generic.size())
            throw LuaRuntimeError("Invalid generic icon key: "+key);
        set.generic[slot]=cache.File(String(it.Value()).c_str(),0);
    }
}
void LoadStatusIcons(StrategicIconSet& set,BatchTextureCache& cache,lua_State* state) {
    auto load=[&](IconTexture& dst,const char* table,const char* key) {
        const auto value=LuaRawField(ImportIcons(state,table),key);
        if (!value.Push()) return;
        bool isString=lua_type(state,-1)==LUA_TSTRING;
        lua_pop(state,1);
        if (isString) dst=cache.File(String(value).c_str(),0);
    };
    load(set.pause,"PauseIcons","PauseRest");
    load(set.stunned,"StunnedIcons","StunnedRest");
}
} // namespace draw
} // namespace Moho
