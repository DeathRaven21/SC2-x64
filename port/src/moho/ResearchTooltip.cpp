#include "ResearchTooltip.h"
#include "LuaTable.h"
#include "gpg/Str.h"
#include <vector>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
char key;
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};

void Buffs(lua_State* L) {
    lua_pushlightuserdata(L,&key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    if (!lua_isnil(L,-1)) return;
    lua_pop(L,1);
    lua_newtable(L);
    lua_pushlightuserdata(L,&key);
    lua_pushvalue(L,-2);
    lua_rawset(L,LUA_REGISTRYINDEX);
}

int RegisterBuff(lua_State* L) {                                             // 0xc02bf0
    const char* name=lua_tostring(L,1);
    if (name && lua_istable(L,2)) {
        Stack stack{L};
        Buffs(L);
        lua_getfield(L,-1,name);
        if (lua_isnil(L,-1)) {
            // The original inserts into the map. A second entry with the
            // same name leaves the first table in place.
            lua_pushvalue(L,2);
            lua_setfield(L,-3,name);
        }
    }
    if (lua_gettop(L)==0) lua_pushnil(L);
    return 1;
}

constexpr LuaBinding form{"UIRegisterResearchBuff",
    "UIRegisterResearchBuff - Registers a buff so we can use it for tooltips.",RegisterBuff};

bool Value(lua_State* L,const std::vector<std::string>& parts,double& number) {
    Stack stack{L};
    Buffs(L);
    lua_getfield(L,-1,parts[0].c_str());
    if (!lua_istable(L,-1)) return false;
    auto field=LuaRawField(LuaObject(L,-1),parts[1].c_str());
    // 0xc016d0 takes the first value, whether the key is Add or Mult.
    LuaTableIterator it(field);
    number=0;
    if (it && it.Value().Push()) number=float(lua_tonumber(L,-1));
    if (parts.size()==3) {
        auto& mode=parts[2];
        if (mode=="Percentage" || mode=="percentage") number*=100.;
        else if (mode=="PercentageNegative" || mode=="percentagenegative") number*=-100.;
    }
    return true;
}
} // namespace

ResearchTooltip::ResearchTooltip(lua_State* L):mState(L) {
    RegisterLuaBindings(L,&form,1,nullptr);
}

void ResearchTooltip::Load() {
    Stack stack{mState};
    lua_getglobal(mState,"doscript");
    lua_pushliteral(mState,"/lua/user/ResearchBuffAccess.lua");
    if (lua_pcall(mState,1,0,0)) {
        const char* reason=lua_tostring(mState,-1);
        throw LuaRuntimeError(reason?reason:"ResearchBuffAccess.lua");
    }
}

std::string ResearchTooltip::Expand(const std::string& localized) const {
    std::string result;
    size_t first=0;
    for (;;) {
        auto left=localized.find('<',first);
        if (left==std::string::npos) break;
        auto right=localized.find('>',left+1);
        if (right==std::string::npos) break;
        auto text=localized.substr(left+1,right-left-1);
        std::vector<std::string> parts;
        gpg::STR_GetTokens(text.c_str(),",",&parts);
        double number;
        result.append(localized,first,left-first);
        if (parts.size()>=2 && Value(mState,parts,number))
            result+=gpg::STR_Printf("%0.0f",number);
        else
            // Keep unrecognized markup intact and continue to the next tag.
            result.append(localized,left,right-left+1);
        first=right+1;
    }
    result.append(localized,first,std::string::npos);
    return result;
}
} // namespace Moho
