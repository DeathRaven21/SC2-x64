#include "KoreLuaInternal.h"
#include <cstring>
#include <unordered_set>
extern "C" {
#include <lstate.h>
#include <lgc.h>
#include <lundump.h>
}

namespace Moho::Kore::detail {
namespace {
InternString* Text(State& state,const TString* s) {
    return s ? state.Intern(std::string(getstr(s),s->tsv.len)) : nullptr;
}
Value Constant(State& state,const TValue* v) {
    switch (ttype(v)) {
    case LUA_TNIL: return {};
    case LUA_TBOOLEAN: return Value::Integer(bvalue(v));
    case LUA_TNUMBER: return Value::Numeric(nvalue(v));
    case LUA_TSTRING: return Value::Reference(Value::String,Text(state,rawtsvalue(v)));
    default: throw LuaRuntimeError("invalid Lua method constant");
    }
}
} // namespace

Method* Bridge::CaptureMethod(const void* proto,unsigned depth) {
    auto* p=static_cast<const Proto*>(proto);
    if (!p || depth>120) throw LuaRuntimeError("invalid Lua method");
    if (auto it=prototypes.find(p);it!=prototypes.end()) return it->second;
    auto* m=state.NewMethod();
    prototypes.emplace(p,m);
    m->nups=p->nups;
    m->parameters=p->numparams;
    m->vararg=p->is_vararg;
    m->maxStack=p->maxstacksize;
    m->firstLine=p->linedefined;
    m->lastLine=p->lastlinedefined;
    for (int i=0;i<p->sizek;++i) m->constants.push_back(Constant(state,p->k+i));
    for (int i=0;i<p->sizecode;++i) m->code.push_back(p->code[i]);
    for (int i=0;i<p->sizep;++i) m->methods.push_back(CaptureMethod(p->p[i],depth+1));
    for (int i=0;i<p->sizelineinfo;++i) m->lines.push_back(p->lineinfo[i]);
    for (int i=0;i<p->sizelocvars;++i) {
        const auto& local=p->locvars[i];
        m->locals.push_back({Text(state,local.varname),local.startpc,local.endpc});
    }
    for (int i=0;i<p->sizeupvalues;++i) m->upvalueNames.push_back(Text(state,p->upvalues[i]));
    m->source=Text(state,p->source);
    return m;
}

Value Bridge::CaptureFunction(int index,unsigned depth) {
    auto* closure=static_cast<const Closure*>(lua_topointer(L,index));
    if (!closure || closure->c.isC) throw LuaRuntimeError("expected Lua function");
    const auto& fn=closure->l;
    auto* saved=state.NewFunction();
    auto result=Value::Reference(Value::Function,saved);
    captured.emplace(closure,result);
    references.try_emplace(saved,L,index);
    saved->method=CaptureMethod(fn.p,depth);
    saved->flags=fn.capturesLocal;
    lua_getfenv(L,index);
    saved->environment=Capture(lua_gettop(L),depth+1);
    lua_pop(L,1);
    for (unsigned i=0;i<fn.nupvalues;++i) {
        const auto* cell=fn.upvals[i];
        auto [it,added]=capturedCells.try_emplace(cell,nullptr);
        if (added) {
            auto* uv=state.NewUpValue();
            it->second=uv;
            // A cell may contain a closure pointing back into this graph.
            setobj2s(L,L->top,cell->v);
            ++L->top;
            uv->value=Capture(lua_gettop(L),depth+1);
            lua_pop(L,1);
            saved->upvalues.push_back(uv);
        } else saved->upvalues.push_back(it->second);
    }
    return result;
}

namespace {
// Feed a typed method back through Lua's validated binary loader. This also
// roots every partially built prototype during VM allocation and collection.
struct Chunk {
    std::string data;
    std::unordered_set<const Method*> parents;
    static constexpr size_t limit=64u<<20;

    Chunk() {
        static_assert(sizeof(Instruction)==4 && sizeof(lua_Number)==4 && sizeof(int)==4);
        data.resize(LUAC_HEADERSIZE);
        luaU_header(data.data());
    }
    void Raw(const char* p,size_t n) {
        if (n>limit-data.size()) throw LuaRuntimeError("Lua function exceeds archive limit");
        if (n) data.append(p,n);
    }
    template<class T> void Put(T n) { Raw(reinterpret_cast<const char*>(&n),sizeof(n)); }
    void String(InternString* str) {
        if (!str) throw LuaRuntimeError("missing Lua function string");
        Put<size_t>(str->bytes.size()+1);
        Raw(str->bytes.c_str(),str->bytes.size()+1);
    }
    void Code(const Method* m) {
        if (!m || parents.size()>120 || !parents.insert(m).second || m->code.empty())
            throw LuaRuntimeError("invalid nested Lua method");
        if (m->source) String(m->source);
        else Put<size_t>(0);
        Put(m->firstLine);
        Put(m->lastLine);
        Put(m->nups);
        Put(m->parameters);
        Put(m->vararg);
        Put(m->maxStack);
        Put<int>(int(m->code.size()));
        Raw(reinterpret_cast<const char*>(m->code.data()),m->code.size()*4);
        Put<int>(int(m->constants.size()));
        for (const auto& k:m->constants) {
            switch (k.tag) {
            case Value::Nil: Put<unsigned char>(LUA_TNIL); break;
            case Value::Boolean:
                Put<unsigned char>(LUA_TBOOLEAN);
                Put<unsigned char>(k.boolean!=0);
                break;
            case Value::Number: Put<unsigned char>(LUA_TNUMBER); Put(k.number); break;
            case Value::String:
                Put<unsigned char>(LUA_TSTRING);
                String(static_cast<InternString*>(k.pointer));
                break;
            default: throw LuaRuntimeError("invalid Lua constant type");
            }
        }
        Put<int>(int(m->methods.size()));
        for (auto* child:m->methods) Code(child);
        Put<int>(int(m->lines.size()));
        Raw(reinterpret_cast<const char*>(m->lines.data()),m->lines.size()*4);
        Put<int>(int(m->locals.size()));
        for (const auto& v:m->locals) {
            String(v.name);
            Put(v.first);
            Put(v.last);
        }
        Put<int>(int(m->upvalueNames.size()));
        for (auto* name:m->upvalueNames) String(name);
        parents.erase(m);
    }
};

Proto* LinkMethod(lua_State* L,Method* m,Proto* p,std::unordered_map<Method*,void*>& links) {
    auto [it,added]=links.emplace(m,p);
    if (!added) return static_cast<Proto*>(it->second);
    for (int i=0;i<p->sizep;++i) {
        p->p[i]=LinkMethod(L,m->methods[i],p->p[i],links);
        luaC_objbarrier(L,p,p->p[i]);
    }
    return p;
}
} // namespace

void Bridge::PushFunction(KoreClosure* saved,unsigned depth) {
    if (!saved->method || saved->method->nups!=saved->upvalues.size())
        throw LuaRuntimeError("invalid Lua function upvalues");
    Chunk chunk;
    chunk.Code(saved->method);
    if (luaL_loadbuffer(L,chunk.data.data(),chunk.data.size(),"@archive"))
        throw LuaRuntimeError("invalid serialized Lua bytecode");
    const int index=lua_gettop(L);
    auto* closure=clvalue(L->top-1);
    auto& fn=closure->l;
    references.try_emplace(saved,L,index);
    fn.p=LinkMethod(L,saved->method,fn.p,restoredMethods);
    luaC_objbarrier(L,closure,fn.p);
    if (saved->onRead) {
        // The prototype and Lua identity are valid now. A table entry,
        // reflected object or suspended task can keep that exact closure.
        *saved->onRead=[this,saved] {
            struct Restore {
                lua_State* L;
                int top;
                ~Restore() { lua_settop(L,top); }
            } restore{L,lua_gettop(L)};
            CheckSpace(0);
            if (!references.at(saved).Push()) throw LuaRuntimeError("missing Lua closure");
            FillFunction(saved,0);
        };
        return;
    }
    FillFunction(saved,depth);
}

void Bridge::FillFunction(KoreClosure* saved,unsigned depth) {
    if (saved->environment.tag!=Value::Table)
        throw LuaRuntimeError("invalid Lua function environment");
    const int index=lua_gettop(L);
    auto* closure=clvalue(L->top-1);
    auto& fn=closure->l;
    fn.capturesLocal=saved->flags;
    Push(saved->environment,depth+1);
    if (!lua_istable(L,-1) || !lua_setfenv(L,index))
        throw LuaRuntimeError("invalid Lua environment");
    for (unsigned i=0;i<fn.nupvalues;++i) {
        auto* cell=saved->upvalues[i];
        if (!cell) throw LuaRuntimeError("missing Lua upvalue");
        cellUsers.emplace(cell,std::make_pair(closure,i));
        auto [it,added]=restoredCells.emplace(cell,fn.upvals[i]);
        if (!added) {
            fn.upvals[i]=static_cast<UpVal*>(it->second);
            luaC_objbarrier(L,closure,fn.upvals[i]);
            continue;
        }
        // The public 5.1 setter only handles named cells. A stripped method
        // still carries nups and the same shared cell identities.
        auto fill=[this,cell,depth] {
            struct Restore {
                lua_State* L;
                int top;
                ~Restore() { lua_settop(L,top); }
            } restore{L,lua_gettop(L)};
            Push(cell->value,depth+1);
            // PushThread can have replaced the provisional cell with a
            // live one. Its stack slot is the authoritative value then.
            auto* uv=static_cast<UpVal*>(restoredCells.at(cell));
            if (uv->v==&uv->u.value) {
                setobj(L,uv->v,L->top-1);
                luaC_barrier(L,uv,uv->v);
            }
        };
        // A table containing a suspended task may be the same table
        // captured by its closure. Share the cell now and fill it once.
        if (cell->onRead) *cell->onRead=fill;
        else fill();
    }
}
} // namespace Moho::Kore::detail
