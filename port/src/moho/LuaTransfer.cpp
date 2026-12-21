#include "LuaTransfer.h"
#include "../gpg/FloatMath.h"
#include "gpg/MemBufferStream.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <unordered_set>
extern "C" {
#include <lua.h>
#include <lstate.h>
}

namespace Moho {
namespace {
enum Tag : unsigned char { Number, String, Nil, Boolean, TableBegin, TableEnd };
struct Top {
    lua_State* L;
    int top;
    explicit Top(lua_State* state) : L(state),top(L ? lua_gettop(L) : 0) {}
    ~Top() { if (L) lua_settop(L,top); }
};
void Reserve(lua_State* L,unsigned depth) {
    if (!L || depth>128 || !lua_checkstack(L,6))
        throw LuaRuntimeError("Lua transfer nesting limit");
}
struct Visit {
    std::unordered_set<const void*>& path;
    const void* id;
    Visit(std::unordered_set<const void*>& s,const void* value) : path(s),id(value) {
        if (!path.insert(id).second) throw LuaRuntimeError("cyclic Lua message");
    }
    ~Visit() { path.erase(id); }
};

struct Transfer {
    lua_State* source;
    std::unordered_set<const void*> path;
    explicit Transfer(lua_State* L) : source(L) {}
    // A cloned table may share the source stack. Keep absolute indices
    // across calls, including when a copied key is itself a table.
    bool Copy(int index,lua_State* dest,unsigned depth) {
        Reserve(source,depth);
        Reserve(dest,depth);
        int type=lua_type(source,index);
        if (type==LUA_TTABLE) {
            Visit visit(path,lua_topointer(source,index));
            lua_newtable(dest);
            int result=lua_gettop(dest);
            lua_pushnil(source);
            while (lua_next(source,index)) {
                int value=lua_gettop(source);
                if (!Copy(value-1,dest,depth+1) || lua_isnil(dest,-1))
                    throw LuaRuntimeError("invalid Lua message key");
                if (!Copy(value,dest,depth+1)) lua_pushnil(dest);
                lua_rawset(dest,result);
                lua_pop(source,1);
            }
            return true;
        }
        if (G(source)==G(dest)) {
            lua_pushvalue(source,index);
            if (source!=dest) lua_xmove(source,dest,1);
            return true;
        }
        switch (type) {
        case LUA_TNIL: lua_pushnil(dest); break;
        case LUA_TBOOLEAN: lua_pushboolean(dest,lua_toboolean(source,index)); break;
        case LUA_TNUMBER: lua_pushnumber(dest,lua_tonumber(source,index)); break;
        case LUA_TSTRING: lua_pushstring(dest,lua_tostring(source,index)); break;
        case LUA_TUSERDATA: {
            auto size=lua_objlen(source,index);
            if (size<sizeof(gpg::RType*)) throw LuaRuntimeError("missing userdata type");
            auto** header=static_cast<gpg::RType**>(lua_touserdata(source,index));
            auto* t=*header;
            const auto& types=gpg::RTYPE_GetList();
            if (!t || std::find(types.begin(),types.end(),t)==types.end() ||
                t->mSize<0 || size!=sizeof(t)+t->mSize)
                throw LuaRuntimeError("invalid Lua message userdata");
            LuaObject copy;
            copy.AssignRefCopy(dest,{header+1,t});
            if (!copy.PushArgument(dest).IsPresent()) throw LuaRuntimeError("Lua userdata copy failed");
            break;
        }
        default: return false;
        }
        return true;
    }
    bool Write(int index,gpg::Stream& out,unsigned depth) {
        Reserve(source,depth);
        switch (lua_type(source,index)) {
        case LUA_TNIL: out.PutByte(Nil); return true;
        case LUA_TBOOLEAN:
            out.PutByte(Boolean);
            out.PutByte(char(lua_toboolean(source,index)!=0));
            return true;
        case LUA_TNUMBER: {
            out.PutByte(Number);
            float value=gpg::LoadX87(lua_tonumber(source,index));
            return out.WriteBlock(reinterpret_cast<const char*>(&value),4);
        }
        case LUA_TSTRING: {
            out.PutByte(String);
            auto* text=lua_tostring(source,index);
            auto length=std::strlen(text);
            if (length>=std::numeric_limits<unsigned>::max()) throw LuaRuntimeError("oversize Lua string");
            return out.WriteBlock(text,unsigned(length)+1);
        }
        case LUA_TTABLE: {
            Visit visit(path,lua_topointer(source,index));
            out.PutByte(TableBegin);
            bool complete=true;
            lua_pushnil(source);
            while (lua_next(source,index)) {
                int value=lua_gettop(source);
                if (!Write(value-1,out,depth+1)) complete=false;
                if (!Write(value,out,depth+1)) complete=false;
                lua_pop(source,1);
            }
            out.PutByte(TableEnd);
            return complete;
        }
        default: out.PutByte(Nil); return false;
        }
    }
};

void Read(gpg::Stream& in,lua_State* L,unsigned depth) {
    Reserve(L,depth);
    switch (in.GetByte()) {
    case Number: {
        float value=0;
        if (in.ReadBlock(reinterpret_cast<char*>(&value),4)==4)
            lua_pushnumber(L,gpg::LoadX87(value));
        else lua_pushnil(L);
        break;
    }
    case String: {
        auto text=in.ReadCString();
        lua_pushlstring(L,text.data(),text.size());
        break;
    }
    case Boolean: {
        int b=in.GetByte();
        if (b<0) lua_pushnil(L);
        else lua_pushboolean(L,b);
        break;
    }
    case TableBegin: {
        lua_newtable(L);
        int table=lua_gettop(L);
        while (LuaPeekByte(in)!=TableEnd) {
            Read(in,L,depth+1);
            if (lua_isnil(L,-1)) { lua_pop(L,1); return; }
            Read(in,L,depth+1);
            if (lua_isnil(L,-1)) { lua_pop(L,2); return; }
            if (lua_type(L,-2)==LUA_TNUMBER) {
                float key=lua_tonumber(L,-2);
                if (key!=key) throw LuaRuntimeError("invalid Lua message key");
            }
            lua_rawset(L,table);
        }
        in.GetByte();
        break;
    }
    default: lua_pushnil(L); break;
    }
}
} // namespace

int LuaPeekByte(gpg::Stream& in) {
    int byte=in.GetByte();
    if (byte<0) return 255;
    if (in.mReadPos!=in.mReadStart) --in.mReadPos;
    else in.VirtUnGetByte(byte);
    return byte;
}
LuaObject LuaCopyObject(const LuaObject& object,lua_State* dest) {
    Top source(object.State()),target(dest);
    if (!source.L || !dest) return {};
    Reserve(source.L,0);
    if (!object.Push()) return {};
    Transfer tx(source.L);
    if (!tx.Copy(lua_gettop(source.L),dest,0)) return {};
    return LuaObject(dest,-1);
}
bool LuaWriteObject(const LuaObject& object,gpg::Stream& out) {
    Top source(object.State());
    if (!source.L) { out.PutByte(Nil); return true; }
    Reserve(source.L,0);
    if (!object.Push()) { out.PutByte(Nil); return true; }
    return Transfer(source.L).Write(lua_gettop(source.L),out,0);
}
LuaObject LuaReadObject(gpg::Stream& in,lua_State* L) {
    Top restore(L);
    Read(in,L,0);
    return LuaObject(L,-1);
}
std::string LuaEncode(const LuaObject& object) {
    gpg::MemBufferStream out(256);
    LuaWriteObject(object,out);
    auto bytes=out.mOutput;
    return {bytes.mBegin,size_t(out.mWritePos-out.mWriteStart)};
}
LuaObject LuaDecode(const std::string& data,lua_State* L) {
    if (data.size()>=0x80000000u) throw LuaRuntimeError("oversize Lua message");
    gpg::MemBufferStream in(256);
    in.WriteBlock(data.data(),unsigned(data.size()));
    return LuaReadObject(in,L);
}
} // namespace Moho
