#pragma once
#include "KoreLua.h"
#include "KoreArchive.h"
#include "LuaObject.h"
#include <cmath>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho::Kore {
namespace detail {
inline std::string Bytes(lua_State* L,int index) {
    size_t size=0;
    const char* data=lua_tolstring(L,index,&size);
    if (!data) throw LuaRuntimeError("string required");
    return {data,size};
}

inline int Tag(lua_State* L,int index) {
    switch (lua_type(L,index)) {
    case LUA_TTABLE: return Value::Table;
    case LUA_TFUNCTION: return lua_iscfunction(L,index) ? Value::CFunction : Value::Function;
    case LUA_TUSERDATA: return Value::Userdata;
    case LUA_TTHREAD: return Value::Thread;
    default: return Value::Nil;
    }
}

// The original's two indexes are ordinary tables in the thread globals.
// Lookups and traversal must bypass __index, __newindex and __pairs.
struct Bridge {
    lua_State* L;
    State state;
    std::unordered_map<const void*,Value> captured;
    std::unordered_map<void*,LuaReference> references;
    std::unordered_map<lua_State*,State*> threads;
    std::unordered_map<void*,gpg::RType**> pendingData;
    std::unordered_map<const void*,Method*> prototypes;
    std::unordered_map<const void*,UpValue*> capturedCells;
    std::unordered_map<UpValue*,void*> restoredCells;
    std::unordered_multimap<UpValue*,std::pair<void*,unsigned>> cellUsers;
    std::unordered_map<Method*,void*> restoredMethods;
    size_t remaining=1u<<22;
    Method* CaptureMethod(const void* proto,unsigned depth);
    Value CaptureFunction(int index,unsigned depth);
    void PushFunction(KoreClosure*,unsigned depth);
    void FillFunction(KoreClosure*,unsigned depth);
    Value CaptureThread(int index,unsigned depth);
    void PushThread(State*,unsigned depth,lua_State* target=nullptr);
    void FillThread(State*,unsigned depth,lua_State*);

    Value CaptureUserData(int index,unsigned depth);
    void ConstructUserData(UserData&,bool script);
    void BindUserData(void* id,unsigned depth);
    ~Bridge();
    explicit Bridge(lua_State* vm) : L(vm) {
        state.constructUserData=[this](UserData& data,bool script){ ConstructUserData(data,script); };
        state.resolveName=[this](const std::string& name){ return Resolve(name); };
    }
    void CheckSpace(unsigned depth) const {
        if (depth>120 || !lua_checkstack(L,8)) throw LuaRuntimeError("Lua archive nesting limit");
    }
    bool Index(const char* key) {
        lua_pushstring(L,key);
        lua_rawget(L,LUA_GLOBALSINDEX);
        if (lua_istable(L,-1)) return true;
        lua_pop(L,1);
        return false;
    }
    InternString* FindName(int index) {
        if (!Index("__serialize_name_for_object")) return nullptr;
        lua_pushvalue(L,index);
        lua_rawget(L,-2);
        InternString* result=nullptr;
        if (lua_type(L,-1)==LUA_TSTRING) result=state.Intern(Bytes(L,-1));
        lua_pop(L,2);
        if (result) return result;
        switch (lua_koreiterator(L,index)) {
        case 1: return state.Intern("_G.__kore_intern_next");
        case 2: return state.Intern("_G.__kore_intern_inext");
        case 3: return state.Intern("_G.__kore_next_placeholder");
        default: return nullptr;
        }
    }
    Value Named(int index,int tag,const std::string& name) {
        auto* id=lua_topointer(L,index);
        auto it=captured.find(id);
        if (it!=captured.end()) return it->second;
        // Named tables can also be reached through a table's metatable
        // pointer. Keep a distinct typed placeholder for each identity.
        auto value=Value::Reference(tag,state.NewTable(0,0x80000000u));
        captured.emplace(id,value);
        references.try_emplace(value.pointer,L,index);
        state.Name(value,name);
        return value;
    }
    Value Resolve(const std::string& name) {
        CheckSpace(0);
        if (!Index("__serialize_object_for_name")) return {};
        lua_pushlstring(L,name.data(),name.size());
        lua_rawget(L,-2);
        auto tag=Tag(L,-1);
        auto value=tag ? Named(lua_gettop(L),tag,name) : Value{};
        lua_pop(L,2);
        return value;
    }
    Value Capture(int index,unsigned depth) {
        CheckSpace(depth);
        switch (lua_type(L,index)) {
        case LUA_TNIL: return {};
        case LUA_TBOOLEAN: return Value::Integer(lua_toboolean(L,index));
        case LUA_TNUMBER: return Value::Numeric(float(lua_tonumber(L,index)));
        case LUA_TSTRING: return Value::Reference(Value::String,state.Intern(Bytes(L,index)));
        }
        auto tag=Tag(L,index);
        if (!tag) throw LuaRuntimeError("unsupported Lua archive value");
        auto* id=lua_topointer(L,index);
        auto seen=captured.find(id);
        if (seen!=captured.end()) return seen->second;
        if (auto* name=FindName(index)) return Named(index,tag,name->bytes);
        if (tag==Value::Function) return CaptureFunction(index,depth);
        if (tag==Value::Thread) return CaptureThread(index,depth);
        if (tag==Value::Userdata) return CaptureUserData(index,depth);
        if (tag!=Value::Table) throw LuaRuntimeError("unregistered Lua archive object");
        unsigned sizes[2]{};
        lua_tablecapacities(L,index,sizes);
        auto* table=state.NewTable(sizes[0],0x80000000u|sizes[1]);
        auto result=Value::Reference(Value::Table,table);
        captured.emplace(id,result);
        // Keep identities alive across separate reflected-object writes.
        // A collected table's address can otherwise be reused in this VM.
        references.try_emplace(result.pointer,L,index);
        if (lua_getmetatable(L,index)) {
            table->metatable=static_cast<SmallTable*>(Capture(lua_gettop(L),depth+1).pointer);
            lua_pop(L,1);
        }
        lua_pushnil(L);
        while (lua_next(L,index)) {
            int top=lua_gettop(L);
            auto key=Capture(top-1,depth+1);
            auto value=Capture(top,depth+1);
            table->entries.emplace_back(key,value);
            lua_pop(L,1);
        }
        return result;
    }
    void Push(Value value,unsigned depth) {
        CheckSpace(depth);
        switch (value.tag) {
        case Value::Nil: lua_pushnil(L); return;
        case Value::Boolean: lua_pushboolean(L,value.boolean); return;
        case Value::Number: lua_pushnumber(L,value.number); return;
        case Value::String: {
            auto* s=static_cast<InternString*>(value.pointer);
            if (!s) throw LuaRuntimeError("missing Lua string");
            lua_pushlstring(L,s->bytes.data(),s->bytes.size());
            return;
        }
        }
        auto it=references.find(value.pointer);
        if (it!=references.end()) {
            it->second.Push();
            if (value.tag==Value::Userdata) BindUserData(value.pointer,depth);
            return;
        }
        if (value.tag==Value::Thread && value.pointer) {
            PushThread(static_cast<State*>(value.pointer),depth);
            return;
        }
        if (value.tag==Value::Function && value.pointer) {
            PushFunction(static_cast<KoreClosure*>(value.pointer),depth);
            return;
        }
        if (value.tag!=Value::Table || !value.pointer) throw LuaRuntimeError("missing Lua object");
        auto& t=*static_cast<SmallTable*>(value.pointer);
        // A tiny text archive can request arbitrarily large empty tables.
        // Charge the actual rounded capacities before entering the allocator.
        auto hash=t.hashSize^0x80000000u;
        if (size_t(t.arraySize)+hash>remaining) throw LuaRuntimeError("Lua archive table limit");
        remaining-=size_t(t.arraySize)+hash;
        lua_createtable(L,int(t.arraySize),int(hash));
        references.try_emplace(&t,L,lua_gettop(L));
        if (t.onRead) {
            // A nested archive read has asked for this table before the
            // outer loop got to its nil terminator. Give the caller the
            // same Lua table now and fill it at the terminator.
            *t.onRead=[this,&t] {
                struct Restore {
                    lua_State* L;
                    int top;
                    ~Restore() { lua_settop(L,top); }
                } restore{L,lua_gettop(L)};
                CheckSpace(0);
                if (!references.at(&t).Push()) throw LuaRuntimeError("missing Lua table");
                FillTable(t,0);
            };
            return;
        }
        FillTable(t,depth);
    }
    void FillTable(SmallTable& t,unsigned depth) {
        int table=lua_gettop(L);
        // 0x4e1190 skips the setter for a null metatable, leaving the
        // newly allocated table's state-wide default intact.
        if (t.metatable) {
            Push(Value::Reference(Value::Table,t.metatable),depth+1);
            lua_setmetatable(L,table);
        }
        for (auto& [key,item]:t.entries) {
            if (!key.tag || (key.tag==Value::Number && std::isnan(key.number)))
                throw LuaRuntimeError("invalid Lua archive key");
            Push(key,depth+1);
            Push(item,depth+1);
            lua_rawset(L,table);
        }
    }
};
} // namespace detail
} // namespace Moho::Kore
