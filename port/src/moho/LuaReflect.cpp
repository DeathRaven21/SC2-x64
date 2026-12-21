#include "LuaReflect.h"
#include "LuaTable.h"
#include "RefDigest.h"
#include "ScriptAccess.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cstdint>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using gpg::RRef;
struct Restore {
    lua_State* state;
    int top;
    explicit Restore(lua_State* L) : state(L),top(lua_gettop(L)) {}
    ~Restore() { lua_settop(state,top); }
};

template<class T>
const T* As(const RRef& ref) {
    return static_cast<T*>(gpg::REF_UpcastStatic(ref,gpg::RTYPE_Of<T>()).mObj);
}

bool Scalar(lua_State* L,const RRef& ref) {
    if (auto* p=As<float>(ref)) lua_pushnumber(L,*p);
    else if (auto* p=As<int>(ref)) lua_pushnumber(L,float(*p));
    else if (auto* p=As<unsigned>(ref)) lua_pushnumber(L,float(*p));
    else if (auto* p=As<char>(ref)) lua_pushnumber(L,float(*p));
    else if (auto* p=As<unsigned char>(ref)) lua_pushnumber(L,float(*p));
    else if (auto* p=As<bool>(ref)) lua_pushboolean(L,*reinterpret_cast<const unsigned char*>(p));
    else return false;
    return true;
}

int Count(const LuaObject& table) {
    auto* L=table.State();
    Restore guard(L);
    table.Push();
    return int(lua_objlen(L,-1));
}

LuaObject At(const LuaObject& table,int i) {
    auto* L=table.State();
    Restore guard(L);
    table.Push();
    lua_rawgeti(L,-1,i);
    return LuaObject(L,-1);
}

std::string Text(const LuaObject& object) {
    auto* L=object.State();
    Restore guard(L);
    object.Push();
    return lua_tostring(L,-1);
}

bool EnumFlags(const LuaObject& table,const RRef& dst) {                        // 0x503b10
    std::string flags;
    for (LuaTableIterator it(table);it;++it) {
        if (!LuaStringCompatible(it.Key())) return false;
        auto* L=table.State();
        Restore guard(L);
        it.Value().Push();
        if (lua_toboolean(L,-1)) {
            if (!flags.empty()) flags+='|';
            flags+=Text(it.Key());
        }
    }
    return dst.mType->SetLexical(dst,flags.empty() ? "0" : flags.c_str());
}
} // namespace

void REF_ToLua(const RRef& src,LuaObject& dst) {
    auto* L=dst.State();
    if (!L || !src.mType || !src.mObj) throw LuaRuntimeError("invalid reflected value");
    Restore guard(L);
    if (Scalar(L,src)) {
        dst=LuaObject(L,-1);
        return;
    }
    if (src.mType->IsPointer()) {
        if (REF_GetCount(src)) REF_ToLua(REF_Subscript(src,0),dst);
        else dst=LuaNil(L);
        return;
    }
    if (src.mType->IsIndexed()) {
        int count=REF_GetCount(src);
        if (!LuaIsTable(dst)) {
            lua_createtable(L,count,0);
            dst=LuaObject(L,-1);
            lua_pop(L,1);
        }
        int oldCount=Count(dst);
        for (int i=1;i<=count;++i) {
            auto value=At(dst,i);
            REF_ToLua(REF_Subscript(src,i-1),value);
            dst.Push();
            value.Push();
            lua_rawseti(L,-2,i);
            lua_pop(L,1);
        }
        for (int i=count+1;i<=oldCount;++i) {
            dst.Push();
            lua_pushnil(L);
            lua_rawseti(L,-2,i);
            lua_pop(L,1);
        }
        return;
    }
    unsigned count=ScriptFieldCount(src);
    if (!count) {
        auto value=REF_GetLexical(src);
        lua_pushstring(L,value.c_str());
        dst=LuaObject(L,-1);
        return;
    }
    if (!LuaIsTable(dst)) {
        lua_createtable(L,0,int(count));
        dst=LuaObject(L,-1);
        lua_pop(L,1);
    }
    for (unsigned i=0;i<count;++i) {
        auto* name=src.mType->mFields[i].mName;
        auto value=LuaRawField(dst,name);
        REF_ToLua(REF_GetField(src,i),value);
        dst.Push();
        lua_pushstring(L,name);
        value.Push();
        lua_rawset(L,-3);
        lua_pop(L,1);
    }
}

LuaObject REF_ToLua(const RRef& source,lua_State* L) {
    auto result=LuaNil(L);
    REF_ToLua(source,result);
    return result;
}

bool REF_FromLua(const LuaObject& src,const RRef& dst,bool ignoreUnknown) {
    auto* L=src.State();
    if (!L || !dst.mObj || !dst.mType) return false;
    if (LuaStringCompatible(src)) return dst.mType->SetLexical(dst,Text(src).c_str());
    if (!LuaIsTable(src)) {
        Restore guard(L);
        src.Push();
        return lua_isboolean(L,-1) && dst.mType->SetLexical(dst,lua_toboolean(L,-1) ? "1" : "0");
    }
    if (dst.mType->IsEnumType()) return EnumFlags(src,dst);
    bool ok=true;
    if (auto* index=dst.mType->IsIndexed()) {
        int count=Count(src);
        int available=index->GetCount(dst.mObj);
        if (available!=count) {
            index->SetCount(dst.mObj,unsigned(count));
            // A fixed-size index or a pointer may decline the resize.
            if (available<count) available=index->GetCount(dst.mObj);
        }
        if (count>available) ok=false;
        for (int i=0;i<count && i<available;++i) {
            auto item=REF_Subscript(dst,i);
            if (!REF_FromLua(At(src,i+1),item,true)) ok=false;
        }
        return ok;
    }
    for (LuaTableIterator it(src);it;++it) {
        if (!LuaStringCompatible(it.Key())) {
            ok=false;
            continue;
        }
        auto key=Text(it.Key());
        auto* field=dst.mType->GetFieldNamed(key.c_str());
        if (!field) {
            if (!ignoreUnknown) ok=false;
            continue;
        }
        auto context=gpg::STR_Printf("Initializing field %s of %s at 0x%08llx",key.c_str(),
                                     ScriptTypeName(dst),static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(dst.mObj)));
        gpg::LogContext scope(context.c_str());
        RRef target{static_cast<char*>(dst.mObj)+field->mOffset,field->mType};
        if (!REF_FromLua(it.Value(),target,true)) ok=false;
    }
    return ok;
}
} // namespace Moho
