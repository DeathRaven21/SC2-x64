#include "EntityScript.h"
#include "LuaCallObserver.h"
#include "Entity.h"
#include <initializer_list>
extern "C" {
#include <lua.h>
}

namespace Moho {
// 0x691c00 / 0x6921d0 and 0x78e550 / 0x78ec00. A missing method has a
// false result. Lua's numeric zero is true, just as it is in game scripts.
static bool QueryMethod(CScriptObject& object,const char* method,Entity* argument) {
    ScopedWeakPtr<CScriptObject> alive(&object);
    auto callback=object.Get(method);
    auto* L=callback.State();
    if (!L || !alive.Get()) return false;
    int top=lua_gettop(L);
    bool result=false;
    if (callback.Push() && lua_toboolean(L,-1) && object.Table().Push()) {
        if (argument && !argument->Table().PushArgument(L).State()) lua_pushnil(L);
        if (!LuaCallback(L,argument?2:1,1,method)) result=lua_toboolean(L,-1)!=0;
    }
    lua_settop(L,top);
    return result;
}

bool TestEntityMethod(CScriptObject& object,const char* method) {
    return QueryMethod(object,method,nullptr);
}
bool TestEntityMethod(Entity& object,const char* method,Entity* argument) {
    return QueryMethod(object,method,argument);
}

// 0x691e10 / 0x6922e0. Preserve numeric string conversion and the zero
// fallback when the method is absent or the protected call fails.
float GetShieldHealth(Entity& object) {
    ScopedWeakPtr<CScriptObject> alive(&object);
    auto callback=object.Get("GetShieldHealth");
    auto* L=callback.State();
    if (!L || !alive.Get()) return 0.f;
    int top=lua_gettop(L);
    float result=0.f;
    if (callback.Push() && lua_toboolean(L,-1) && object.Table().Push() && !LuaCallback(L,1,1,"GetShieldHealth"))
        result=float(lua_tonumber(L,-1));
    lua_settop(L,top);
    return result;
}

namespace {
template<class Object>
void Send(Object& object,const char* method,std::initializer_list<const char*> args,
          const gpg::Vector3* position=nullptr,const bool* flag=nullptr,
          std::initializer_list<float> numbers={},const LuaObject* value=nullptr) {
    ScopedWeakPtr<Object> alive(&object);
    auto callback=object.Get(method);
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    const int top=lua_gettop(L);
    // 0x639b70, 0x767ab0 and 0x70fe00 restore the stack and swallow
    // lua_RuntimeError. Use the protected call status directly on x64.
    if (callback.Push() && lua_toboolean(L,-1) && object.Table().Push()) {
        for (auto* arg:args) lua_pushstring(L,arg);
        if (position) {
            lua_pushnumber(L,position->x);
            lua_pushnumber(L,position->y);
            lua_pushnumber(L,position->z);
        }
        if (flag) lua_pushboolean(L,*flag);                                    // 0x6e6e70
        if (value && !value->PushArgument(L).State()) lua_pushnil(L);
        for (float n:numbers) lua_pushnumber(L,n);                             // 0x819950
        int count=1+int(args.size()+numbers.size())+(position?3:0)+(flag?1:0)+(value?1:0);
        LuaCallback(L,count,0,method);
    }
    // No access to object after a callback that may destroy it.
    lua_settop(L,top);
}
} // namespace

void CallEntityMethod(CScriptObject& object,const char* name) {
    Send(object,name,{});
}

void CallEntityIntegerMethod(CScriptObject& object,const char* name,int value) {
    Send(object,name,{},nullptr,nullptr,{float(value)});                       // 0x72bde0
}

void CallEntityMethod(CScriptObject& object,const char* name,bool flag) {
    Send(object,name,{},nullptr,&flag);
}

void CallEntityMethod(CScriptObject& object,const char* name,const char* value) {
    Send(object,name,{value});
}

void CallEntityMethod(CScriptObject& object,const char* name,const char* bone,
                      const gpg::Vector3& position) {
    Send(object,name,{bone},&position);
}

void CallEntityMethod(CScriptObject& object,const char* name,const char* text,
                      int level,int modifier) {
    Send(object,name,{text},nullptr,nullptr,{float(level),float(modifier)});
}

void CallEntityMethod(CScriptObject& object,const char* name,
                      const char* text,const char* state) {
    Send(object,name,{text,state});                                           // 0x650040
}

void CallEntityMethod(Entity& object,const char* name,const char* bone,const LuaObject& value) {
    Send(object,name,{bone},nullptr,nullptr,{},&value);
}

void CallEntityMethod(CScriptObject& object,const char* name,const LuaObject& value) {
    Send(object,name,{},nullptr,nullptr,{},&value);
}

void CallEntityMethod(CScriptObject& object,const char* name,const LuaObject& value,float number) {
    Send(object,name,{},nullptr,nullptr,{number},&value);
}

void CallEntityMethod(Entity& object,const char* name,const LuaObject& value) {
    Send(object,name,{},nullptr,nullptr,{},&value);
}

void CallEntityMethod(Entity& object,const char* name,Entity* other) {
    CallEntityMethod(static_cast<CScriptObject&>(object),name,other);
}

void CallEntityMethod(CScriptObject& object,const char* name,Entity* other) {
    ScopedWeakPtr<CScriptObject> alive(&object);
    auto callback=object.Get(name);
    auto* L=callback.State();
    if (!L || !alive.Get()) return;
    int top=lua_gettop(L);
    if (callback.Push() && lua_toboolean(L,-1) && object.Table().Push()) {
        if (!other || !other->Table().PushArgument(L).State()) lua_pushnil(L);
        LuaCallback(L,2,0,name);
    }
    lua_settop(L,top);
}

void CallEntityMethod(Entity& object,const char* name,float value,float previous) {
    Send(object,name,{},nullptr,nullptr,{value,previous});
}

void CallEntityMethod(Entity& object,const char* name) {
    Send(object,name,{});
}

void CallEntityMethod(Entity& object,const char* name,
                       const char* value,const char* previous) {
    Send(object,name,{value,previous});
}

void CallEntityMethod(CScriptObject& object,const char* method,const char* name,const char* bone,int value) {
    Send(object,method,{name,bone},nullptr,nullptr,{float(value)});
}
} // namespace Moho
