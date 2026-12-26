#include "PrefetchSet.h"
#include "LuaFactory.h"
#include "LuaTable.h"
#include "Path.h"
#include <algorithm>
#include <map>
#include <new>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Groups=std::map<std::string,gpg::RType*>;
Groups& Registry() {                                                          // 0x4d1510
    static Groups groups;
    return groups;
}

std::string String(const LuaObject& value) {
    auto arg=value.PushArgument();
    if (!arg.State()) return {};
    auto* text=arg.ToString();
    std::string result=text ? text : "";
    lua_pop(arg.State(),1);
    return result;
}

struct CPrefetchSetTypeInfo final : gpg::RType {
    CPrefetchSetTypeInfo() {                                                  // 0x4d1680
        gpg::RTYPE_Register(&typeid(CPrefetchSet),this,".?AVCPrefetchSet@Moho@@");
    }
    const char* GetName() const override { return "CPrefetchSet"; }           // 0x4d1710
    void Init() override {                                                    // 0x4d16e0
        mSize=sizeof(CPrefetchSet);
        mFuncs[0]=reinterpret_cast<void*>(New);
        mFuncs[2]=reinterpret_cast<void*>(Delete);
        mFuncs[3]=reinterpret_cast<void*>(Construct);
        mFuncs[5]=reinterpret_cast<void*>(Destroy);
        Finish();
    }
    static gpg::RRef* New(gpg::RRef* result) {                                // 0x4d36c0
        *result=gpg::REF_MakeDynamic(new CPrefetchSet);
        return result;
    }
    static void Delete(void* p) { delete static_cast<CPrefetchSet*>(p); }     // 0x4d3730
    static gpg::RRef* Construct(gpg::RRef* result,void* p) {                   // 0x4d3780
        *result=gpg::REF_MakeDynamic(new(p) CPrefetchSet);
        return result;
    }
    static void Destroy(void* p) { static_cast<CPrefetchSet*>(p)->~CPrefetchSet(); }
};

LuaMetatableFactory& Factory() {                                              // 0x10655c0
    static LuaMetatableFactory factory{LuaSaveSlot::Prefetch};
    return factory;
}

CPrefetchSet& FromLua(lua_State* state) {                                     // 0x4d42b0
    int index=1;
    if (lua_istable(state,index)) {
        lua_pushliteral(state,"_c_object");
        lua_rawget(state,index);
        index=lua_gettop(state);
    }
    auto* type=gpg::RTYPE_Of<CPrefetchSet>();
    if (lua_type(state,index)==LUA_TUSERDATA && lua_objlen(state,index)>=sizeof(type)) {
        auto** header=static_cast<gpg::RType**>(lua_touserdata(state,index));
        const auto& types=gpg::RTYPE_GetList();
        if (*header && std::find(types.begin(),types.end(),*header)!=types.end() &&
            lua_objlen(state,index)==sizeof(type)+(*header)->mSize) {
            auto cast=gpg::REF_UpcastStatic({header+1,*header},type);
            if (cast.mObj) return *static_cast<CPrefetchSet*>(cast.mObj);
        }
    }
    throw LuaRuntimeError("expected CPrefetchSet");
}

int Create(lua_State* state) {                                                // 0x4d1c30, 0x4d41d0
    auto meta=Factory().Get(state);
    if (!LuaIsTable(meta)) throw LuaRuntimeError("invalid CPrefetchSet metatable");
    LuaPushDefault(state,gpg::RTYPE_Of<CPrefetchSet>());                      // 0x4d5760
    meta.Push();
    if (meta.State()!=state) lua_xmove(meta.State(),state,1);
    lua_setmetatable(state,-2);
    return 1;
}
int Update(lua_State* state) {                                                // 0x4d1d20
    auto& host=*static_cast<ResourceFactoryHost*>(LuaBindingContext(state));
    LuaObject groups(state,2);
    FromLua(state).Update(groups,host);
    return 0;
}
int Reset(lua_State* state) {                                                 // 0x4d1e50
    FromLua(state).Reset();
    return 0;
}
template<int (*Function)(lua_State*)> int Bind(lua_State* state) {
    try { return Function(state); }
    catch (const std::exception& error) { lua_pushstring(state,error.what()); }
    catch (...) { lua_pushliteral(state,"prefetch failed"); }
    return lua_error(state);
}
} // namespace

void RegisterPrefetchType(const char* group,gpg::RType* type) {
    Registry()[group]=type;
}

void RegisterPrefetchSetType() { static CPrefetchSetTypeInfo type; }          // 0x10654f0

void CPrefetchSet::Update(const LuaObject& groups,ResourceFactoryHost& host) {
    CPrefetchSet next;
    auto& types=Registry();
    for (LuaTableIterator outer(groups);outer;++outer) {
        auto it=types.find(String(outer.Key()));
        // Unknown groups dereference the map sentinel in the original.
        if (it==types.end()) continue;
        for (LuaTableIterator entries(outer.Value());entries;++entries) {
            auto path=String(entries.Value());
            next.mHandles.push_back({host.Request(path.c_str(),it->second)});
        }
    }
    mHandles.swap(next.mHandles);
}

void CPrefetchSet::Reset() {
    // The MSVC vector releases its references from first to last.
    for (auto& handle:mHandles) handle.mData.reset();
    mHandles.clear();
}

const std::array<LuaBinding,3> PrefetchBindings{{
    {"CreatePrefetchSet","create an empty prefetch set",Bind<Create>},
    {"Update","CPrefetchSet:Update({d3d_textures=..., batch_textures=..., models=..., anims=...})",Bind<Update>},
    {"Reset","CPrefetchSet:Reset()",Bind<Reset>}
}};

void RegisterPrefetchBindings(lua_State* state,ResourceFactoryHost& host) {
    RegisterPrefetchSetType();
    int top=lua_gettop(state);
    RegisterLuaBindings(state,PrefetchBindings.data(),1,&host);
    auto meta=Factory().Get(state);
    meta.Push();
    if (meta.State()!=state) lua_xmove(meta.State(),state,1);
    if (!lua_istable(state,-1)) {
        lua_settop(state,top);
        throw LuaRuntimeError("invalid CPrefetchSet metatable");
    }
    for (unsigned i=1;i<PrefetchBindings.size();++i) {
        lua_pushlightuserdata(state,&host);
        lua_pushcclosure(state,PrefetchBindings[i].callback,1);
        lua_setfield(state,-2,PrefetchBindings[i].name);
    }
    lua_getglobal(state,"moho");
    if (lua_isnil(state,-1)) {
        lua_pop(state,1);
        lua_newtable(state);
        lua_pushvalue(state,-1);
        lua_setglobal(state,"moho");
    }
    if (!lua_istable(state,-1)) {
        lua_settop(state,top);
        throw LuaRuntimeError("invalid moho table");
    }
    lua_pushvalue(state,-2);
    lua_setfield(state,-2,"CPrefetchSet");
    lua_settop(state,top);
}

std::string ResolveResourcePath(const char* path,const char* source) {
    auto directory=PATH_Directory(source,false);
    auto resolved=PATH_Resolve(path,directory.c_str());
    return PATH_Normalize(resolved.c_str());
}
} // namespace Moho
