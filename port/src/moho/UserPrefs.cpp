#include "UserPrefs.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "LuaUtility.h"
#include "LuaCallObserver.h"
#include "gpg/Str.h"
#include <cctype>
#include <climits>
#include <cstdlib>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* L;
    int top=lua_gettop(L);
    ~RestoreTop() { lua_settop(L,top); }
};
LuaObject Table(lua_State* L) {
    RestoreTop stack{L};
    lua_newtable(L);
    return LuaObject(L,-1);
}
LuaObject String(lua_State* L,const std::string& value) {                       // 0xac89b0
    RestoreTop stack{L};
    lua_pushstring(L,value.c_str());
    return LuaObject(L,-1);
}
LuaObject Number(lua_State* L,float value) {
    RestoreTop stack{L};
    lua_pushnumber(L,value);
    return LuaObject(L,-1);
}
LuaObject Index(const LuaObject& value,int index) {
    auto* L=value.State();
    RestoreTop stack{L};
    if (!value.Push() || !lua_istable(L,-1)) return LuaNil(L);
    lua_rawgeti(L,-1,index);
    return LuaObject(L,-1);
}
std::string Text(const LuaObject& value) {
    RestoreTop stack{value.State()};
    auto* text=value.PushArgument().ToString();
    return text ? text:"";
}
template<class T>
T Convert(const LuaObject& value,T fallback,T (LuaArgument::*fn)() const) {
    if (!value.State() || LuaIsNil(value)) return fallback;
    RestoreTop stack{value.State()};
    return (value.PushArgument().*fn)();
}

// LuaPlus GetByName treats a wholly numeric path component as a table
// index. The preference writers below use literal strings for every key.
LuaObject Lookup(LuaObject object,const std::string& path) {
    auto* L=object.State();
    for (std::size_t pos=0;;) {
        if (!LuaIsTable(object)) return LuaNil(L);
        auto next=path.find('.',pos);
        auto part=path.substr(pos,next-pos);
        char* tail=nullptr;
        const char* first=part.c_str();
        auto number=static_cast<float>(std::strtod(first,&tail));
        if (tail!=first) while (std::isspace(static_cast<unsigned char>(*tail))) ++tail;
        if (tail!=first && !*tail) {
            int index=number>=-0x1p31f && number<0x1p31f ? int(number):INT_MIN;
            object=Index(object,index);
        } else object=LuaRawField(object,first);
        if (next==std::string::npos || LuaIsNil(object)) return object;
        pos=next+1;
    }
}
} // namespace

CUserPrefs::CUserPrefs() : root(Table(State())) {}

LuaObject CUserPrefs::Read(const std::string& key) const { return Lookup(root,key); }
LuaObject CUserPrefs::Option(const std::string& key) const {
    auto current=Read("profile.current");
    if (LuaIsNil(current)) return current;
    auto profiles=Read("profile.profiles");
    if (LuaIsNil(profiles)) return profiles;
    auto user=Index(profiles,Convert(current,0,&LuaArgument::ToInteger));
    auto options=Lookup(user,"options");
    return LuaIsTable(options)?Lookup(options,key):options;
}

bool CUserPrefs::ReadBool(const std::string& key,bool fallback) const {
    return Convert(Read(key),fallback,&LuaArgument::ToBoolean);
}
int CUserPrefs::ReadInt(const std::string& key,int fallback) const {
    return Convert(Read(key),fallback,&LuaArgument::ToInteger);
}
float CUserPrefs::ReadFloat(const std::string& key,float fallback) const {
    return Convert(Read(key),fallback,&LuaArgument::ToNumber);
}
unsigned CUserPrefs::ReadHex(const std::string& key,unsigned fallback) const {
    auto value=Read(key);
    if (value.Type()!=LUA_TSTRING && value.Type()!=LUA_TNUMBER) return fallback;
    auto text=Text(value);
    if (text.compare(0,2,"0x")==0) text.erase(0,2);
    return unsigned(gpg::STR_Xtoi(text.c_str()));
}
std::string CUserPrefs::ReadString(const std::string& key,const std::string& fallback) const {
    auto value=Read(key);
    return LuaIsNil(value)?fallback:Text(value);
}
CUserPrefs::Strings CUserPrefs::ReadList(const std::string& key,const Strings& fallback) {
    Strings result=fallback;
    auto list=Read(key);
    if (LuaIsTable(list)) {
        for (int index=1;;++index) {
            auto item=Index(list,index);
            if (LuaIsNil(item)) break;
            result.push_back(Text(item));
        }
    }
    return result;
}

void CUserPrefs::SelectProfile(lua_State* user,const std::string& name,unsigned accountId) {
    auto profiles=Read("profile.profiles");
    int found=-1;
    if (LuaIsTable(profiles)) {
        for (LuaTableIterator it(profiles);it;++it) {
            if (!LuaIsTable(it.Value())) continue;
            auto candidate=LuaRawField(it.Value(),"Name");
            if (candidate.Type()!=LUA_TSTRING || Text(candidate)!=name) continue;
            found=Convert(it.Key(),-1,&LuaArgument::ToInteger);
            break;
        }
    }
    if (found!=-1) {
        auto entry=Index(profiles,found);
        if (!LuaIsTable(entry)) return;
        LuaRawAssign(entry,String(State(),"SteamId"),String(State(),std::to_string(accountId)));
        LuaRawAssign(entry,String(State(),"NetName"),String(State(),name));
        WriteInt("profile.current",found);
    } else if (user) {
        RestoreTop stack{user};
        try {
            auto make=LuaImportedField(user,"/lua/user/prefs.lua","CreateProfile");
            if (!make.PushArgument(user).State()) return;
            lua_pushstring(user,name.c_str());
            LuaCallback(user,1,1,"CreateProfile");
        } catch (const LuaRuntimeError&) {}
    }
}
void CUserPrefs::RefreshProfileName(const std::string& name) {
    auto current=Read("profile.current");
    auto profiles=Read("profile.profiles");
    if (LuaIsNil(current) || !LuaIsTable(profiles)) return;
    auto entry=Index(profiles,Convert(current,0,&LuaArgument::ToInteger));
    if (!LuaIsTable(entry) || LuaIsNil(LuaRawField(entry,"Name"))) return;
    LuaRawAssign(entry,String(State(),"Name"),String(State(),name));
}

void CUserPrefs::Assign(const std::string& path,const LuaObject& value) {
    Strings keys;
    gpg::STR_GetTokens(path.c_str(),".",&keys);
    auto table=root;
    for (std::size_t i=0;i<keys.size();++i) {
        auto key=String(State(),keys[i]);
        if (i+1==keys.size()) {
            LuaRawAssign(table,key,value);
            break;
        }
        auto next=LuaRawField(table,key);
        if (LuaIsNil(next)) {
            next=Table(State());
            LuaRawAssign(table,key,next);
        }
        table=next;
    }
}
void CUserPrefs::WriteBool(const std::string& key,bool value) {                 // 0xacdd90, 0xac8880
    auto* L=State();
    RestoreTop stack{L};
    lua_pushboolean(L,value);
    Assign(key,LuaObject(L,-1));
}
void CUserPrefs::WriteInt(const std::string& key,int value) {                   // 0xace0c0, 0xac88e0
    Assign(key,Number(State(),float(value)));
}
void CUserPrefs::WriteFloat(const std::string& key,float value) {               // 0xace3f0, 0xac8940
    Assign(key,Number(State(),value));
}
void CUserPrefs::WriteHex(const std::string& key,unsigned value) {
    WriteString(key,gpg::STR_Printf("0x%08x",value));
}
void CUserPrefs::WriteString(const std::string& key,const std::string& value) { // 0xace730
    Assign(key,String(State(),value));
}
void CUserPrefs::WriteList(const std::string& key,const Strings& values) {       // 0xacea70, 0xac8a20
    auto* L=State();
    auto list=Table(L);
    int index=1;
    for (auto& text:values)
        LuaRawAssign(list,Number(L,float(index++)),String(L,text));
    Assign(key,list);
}
void CUserPrefs::WriteObject(const std::string& key,const LuaObject& value) {   // 0xaceda0, 0xac8b10
    if (!value.State()) { Assign(key,LuaNil(State())); return; }
    auto local=value.State()==State()?value:LuaCopyObject(value,State());
    if (!local.State()) throw LuaRuntimeError("Unsupported preference value");
    Assign(key,local);
}
} // namespace Moho
