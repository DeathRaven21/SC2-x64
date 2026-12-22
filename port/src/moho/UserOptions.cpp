#include "UserOptions.h"
#include "LuaCallObserver.h"
#include "LuaTable.h"
#include "LuaUtility.h"

namespace Moho {
namespace {
constexpr auto prefs="/lua/user/prefs.lua";
constexpr auto options="/lua/ui/options/optionslogic.lua";
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};

void Push(lua_State* L,const char* value) { lua_pushstring(L,value); }
void Push(lua_State* L,bool value) { lua_pushboolean(L,value); }
void Push(lua_State* L,const LuaObject& value) {
    if (!value.PushArgument(L).State()) lua_pushnil(L);
}

// 0xac7c70, 0xac7d30, 0xac7e00. Even callbacks used for their side
// effects request one Lua result. Keep references alive across the call.
template<class... A>
LuaObject Invoke(lua_State* L,const char* path,const char* method,const A&... args) {
    if (!L) return {};
    RestoreTop stack{L};
    try {
        auto fn=LuaImportedField(L,path,method);
        if (!fn.PushArgument(L).State()) return {};
        (Push(L,args),...);
        if (!LuaCallback(L,sizeof...(args),1,method)) return LuaObject(L,-1);
    } catch (const LuaRuntimeError&) {}
    return {};
}

std::string Text(const LuaObject& object) {
    if (!object.State()) return {};
    RestoreTop stack{object.State()};
    auto* value=object.PushArgument().ToString();
    return value?value:"";
}
template<class T> T Option(lua_State* L,const char* key,T (LuaArgument::*convert)() const) {
    auto object=Invoke(L,prefs,"GetOption",key);
    if (!object.State()) return {};
    RestoreTop stack{object.State()};
    return (object.PushArgument().*convert)();
}
} // namespace

int GetUserOptionInteger(lua_State* L,const char* key) {
    return Option(L,key,&LuaArgument::ToInteger);
}
float GetUserOptionNumber(lua_State* L,const char* key) {
    return Option(L,key,&LuaArgument::ToNumber);
}
std::string GetUserOptionString(lua_State* L,const char* key) {
    return Text(Invoke(L,prefs,"GetOption",key));
}
bool GetUserOption(lua_State* L,const char* key) {
    return Option(L,key,&LuaArgument::ToBoolean);
}
void ApplyUserOptions(lua_State* L) {
    Invoke(L,options,"Apply",true);
}
void SetCustomOptionData(const char* key,const LuaObject& first,const LuaObject& second) {
    Invoke(first.State(),options,"SetCustomData",key,first,second);
}
void EnsureUserProfile(lua_State* L,const char* name) {
    if (!L) return;
    try {
        if (!LuaImportedPredicate(L,prefs,"ProfilesExist")) Invoke(L,prefs,"CreateProfile",name);
    } catch (const LuaRuntimeError&) {}
}
LuaObject CurrentUserProfile(lua_State* L) {
    return Invoke(L,prefs,"GetCurrentProfile");
}
std::string GetUserProfileName(lua_State* L) {
    return Text(LuaRawField(CurrentUserProfile(L),"Name"));
}
} // namespace Moho
