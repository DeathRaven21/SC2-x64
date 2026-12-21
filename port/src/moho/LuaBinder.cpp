#include "LuaBinder.h"
#include <cstring>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
namespace {
struct RestoreTop {
    lua_State* L;
    int top;
    explicit RestoreTop(lua_State* state) : L(state),top(lua_gettop(state)) {}
    ~RestoreTop() { lua_settop(L,top); }
};

void Push(lua_State* L,const LuaObject& object) {
    if (!object.PushArgument(L).IsPresent()) throw LuaRuntimeError("invalid Lua binding value");
}
void PushTable(lua_State* L,const LuaObject& object) {
    Push(L,object);
    if (!lua_istable(L,-1)) throw LuaRuntimeError("Lua binding requires a table");
}
} // namespace

LuaInitGroup::LuaInitGroup(LuaInitGroup*& head,const char* name)
    : mName(name),mNext(head) { head=this; }

void LuaInitGroup::Apply(lua_State* L) {
    mInitialized=true;
    for (auto* entry=mFirst;entry;entry=entry->mNext) entry->Apply(L);
}

CScrLuaInitForm::CScrLuaInitForm(LuaInitGroup& group,const char* name,const char* category,const char* help)
    : mName(name),mCategory(category),mHelp(help),mNext(group.mFirst),mGroup(group) {
    group.mFirst=this;                                                         // 0x501420, 0x500e70
}

CScrLuaInitForm::~CScrLuaInitForm() {
    auto** link=&mGroup.mFirst;
    while (*link!=this) link=&(*link)->mNext;
    *link=mNext;
}

CScrLuaBinder::CScrLuaBinder(LuaInitGroup& group,const LuaBinding& entry,
                             const char* category,const LuaFactory* target,void* context)
    : CScrLuaInitForm(group,entry.name,category,entry.help),
      mCallback(entry.callback),mTarget(target),mContext(context) {}

void CScrLuaBinder::Apply(lua_State* L) const {
    if (!Name() || !mCallback) throw LuaRuntimeError("invalid Lua callback binding");
    auto table=mTarget ? mTarget->Get(L) : LuaObject(L,LUA_GLOBALSINDEX);
    RestoreTop guard(L);
    PushTable(L,table);
    if (mContext) lua_pushlightuserdata(L,mContext);
    lua_pushcclosure(L,mCallback,mContext ? 1 : 0);
    lua_setfield(L,-2,Name());                                                 // 0x50d9a0
}

CScrLuaClassBinder::CScrLuaClassBinder(LuaInitGroup& group,const char* path,
                                       const LuaFactory& factory,const char* category)
    : CScrLuaInitForm(group,path,category,""),mFactory(factory) {}              // 0x4d5860

void CScrLuaClassBinder::Apply(lua_State* L) const {
    const char* path=Name();
    if (!path) throw LuaRuntimeError("missing Lua binding path");
    LuaObject parent(L,LUA_GLOBALSINDEX);
    while (auto* dot=std::strchr(path,'.')) {
        RestoreTop guard(L);
        PushTable(L,parent);
        lua_pushlstring(L,path,dot-path);
        lua_rawget(L,-2);
        if (lua_isnil(L,-1)) {
            lua_pop(L,1);
            lua_newtable(L);
            lua_pushlstring(L,path,dot-path);
            lua_pushvalue(L,-2);
            lua_rawset(L,-4);
        }
        parent=LuaObject(L,-1);
        path=dot+1;
    }
    auto value=mFactory.Get(L);
    RestoreTop guard(L);
    PushTable(L,parent);
    lua_pushstring(L,path);
    Push(L,value);
    lua_rawset(L,-3);
}

CScrLuaBaseClassSpec::CScrLuaBaseClassSpec(LuaInitGroup& group,const LuaFactory& derived,
                                           const LuaFactory& base,const char* category,const char* help)
    : CScrLuaInitForm(group,"base",category,help),mDerived(derived),mBase(base) {} // 0x63d610

void CScrLuaBaseClassSpec::Apply(lua_State* L) const {
    auto derived=mDerived.Get(L);
    auto base=mBase.Get(L);
    RestoreTop guard(L);
    PushTable(L,derived);
    auto length=lua_objlen(L,-1);
    Push(L,base);
    lua_rawseti(L,-2,int(length+1));
}

bool TryLuaChunk(lua_State* L,const char* source) {
    RestoreTop guard(L);
    if (!luaL_loadbuffer(L,source,std::strlen(source),source) && !lua_pcall(L,0,LUA_MULTRET,0))
        return true;
    lua_tostring(L,-1);
    return false;
}
} // namespace Moho
