#include "KoreLuaInternal.h"
#include <algorithm>
#include <unordered_set>
extern "C" {
#include <lstate.h>
#include <ldo.h>
#include <lfunc.h>
#include <lgc.h>
#include <lopcodes.h>
}

namespace Moho::Kore::detail {
namespace {
Value CaptureSlot(Bridge& graph,const TValue& v,unsigned depth) {
    // The for-loop counter uses the boolean tag without normalization.
    if (ttisboolean(&v)) return Value::Integer(bvalue(&v));
    auto* L=graph.L;
    graph.CheckSpace(depth);
    setobj2s(L,L->top,&v);
    ++L->top;
    auto result=graph.Capture(lua_gettop(L),depth);
    lua_pop(L,1);
    return result;
}
int InstructionOffset(const CallInfo& caller) {
    if (!isLua(&caller) || !caller.savedpc) return -1;
    auto* proto=ci_func(&caller)->l.p;
    auto offset=caller.savedpc-proto->code;
    if (offset<0 || offset>proto->sizecode) throw LuaRuntimeError("invalid Lua instruction position");
    return int(offset);
}
} // namespace

Value Bridge::CaptureThread(int index,unsigned depth) {
    lua_State* co=lua_tothread(L,index);
    if (!co) throw LuaRuntimeError("missing Lua thread");
    auto known=threads.find(co);
    if (known!=threads.end()) return Value::Reference(Value::Thread,known->second);
    bool owner=co==L;
    auto* saved=owner ? &state : state.NewThread();
    auto value=Value::Reference(Value::Thread,saved);
    // A LuaPlus wrapper always serializes the low-level thread even
    // when the thread also has a name in the script's object registry.
    threads.emplace(co,saved);
    references.try_emplace(saved,L,index);
    if (owner) return value;
    // Kore starts at logical slot zero. Lua 5.1 reserves a dummy function
    // below that position and a permanent, non-serialized base frame.
    auto* origin=co->stack+1;
    auto& t=saved->thread;
    t.status=co->status==LUA_YIELD ? -2 : int(co->status);
    t.base=int(co->base-origin);
    int top=int(co->top-origin);
    if (top<0 || t.base<0 || t.base>top || (co->ci!=co->base_ci && co->status!=LUA_YIELD))
        throw LuaRuntimeError("cannot save an active Lua thread");
    t.capacity=unsigned(std::max(co->korecapacity,top));
    for (int i=0;i<top;++i) saved->stack.push_back(CaptureSlot(*this,origin[i],depth+1));
    for (auto* call=co->base_ci+1;call<=co->ci;++call) {
        const auto& caller=call[-1];
        t.frames.push_back({int(caller.base-origin),InstructionOffset(caller),isLua(call) ? call->tailcalls : 0,call->nresults});
    }
    t.globals=CaptureSlot(*this,co->l_gt,depth+1);
    for (auto* p=co->openupval;p;p=p->gch.next) {
        auto* uv=ngcotouv(p);
        auto [it,added]=capturedCells.try_emplace(uv,nullptr);
        auto* cell=it->second;
        if (added) {
            it->second=cell=state.NewUpValue();
            cell->value=CaptureSlot(*this,*uv->v,depth+1);
        }
        t.open.emplace_back(int(uv->v-origin),cell);
    }
    return value;
}

namespace {
// Rebuild only a suspended chain ending at a yielding native function.
// Validate all offsets before installing frames or resuming an interpreter.
void RestoreFrames(lua_State* co,const State& saved) {
    const auto& t=saved.thread;
    int count=int(t.frames.size());
    if (!count) {
        if (t.status!=0 || t.base!=0) throw LuaRuntimeError("invalid idle Lua thread");
        return;
    }
    if (t.status!=-2 || count<2 || count>LUAI_MAXCALLS-2)
        throw LuaRuntimeError("unsupported Lua thread continuation");
    auto* origin=co->stack+1;
    int top=int(saved.stack.size());
    std::vector<CallInfo> frames(size_t(count)+1);
    frames[0].func=co->stack;
    frames[0].base=origin;
    frames[0].top=origin+LUA_MINSTACK;
    int function=0;
    for (int i=0;i<count;++i) {
        const auto& raw=t.frames[i];
        auto& prev=frames[i];
        auto& frame=frames[i+1];
        if (i==0) {
            if (raw.callerBase!=0 || raw.instruction!=-1 || raw.results!=LUA_MULTRET)
                throw LuaRuntimeError("invalid Lua thread entry");
        } else {
            if (raw.callerBase!=prev.base-origin || !isLua(&prev))
                throw LuaRuntimeError("invalid Lua caller");
            const auto* proto=ci_func(&prev)->l.p;
            if (raw.instruction<1 || raw.instruction>=proto->sizecode)
                throw LuaRuntimeError("invalid Lua call position");
            prev.savedpc=proto->code+raw.instruction;
            auto ins=prev.savedpc[-1];
            if (GET_OPCODE(ins)!=OP_CALL && GET_OPCODE(ins)!=OP_TAILCALL)
                throw LuaRuntimeError("expected Lua call before suspension");
            function=raw.callerBase+GETARG_A(ins);
            if (raw.results!=GETARG_C(ins)-1 || function+std::max(0,raw.results)>int(prev.top-origin))
                throw LuaRuntimeError("invalid Lua return count");
        }
        if (function<0 || function>=top || !ttisfunction(origin+function))
            throw LuaRuntimeError("missing Lua frame function");
        frame.func=origin+function;
        frame.tailcalls=raw.tailCalls;
        frame.nresults=raw.results;
        auto base=i+1<count ? t.frames[i+1].callerBase : t.base;
        if (base<=function || base>top) throw LuaRuntimeError("invalid Lua frame base");
        frame.base=origin+base;
        if (i+1==count) {
            if (!iscfunction(frame.func)) throw LuaRuntimeError("expected native yield");
            frame.top=co->top+LUA_MINSTACK;
        } else {
            if (!isLua(&frame)) throw LuaRuntimeError("expected Lua frame");
            auto* proto=ci_func(&frame)->l.p;
            if ((!proto->is_vararg || (proto->is_vararg & VARARG_HASARG)) && base!=function+1)
                throw LuaRuntimeError("invalid Lua parameters");
            frame.top=frame.base+proto->maxstacksize;
        }
        if (frame.top>co->stack_last) throw LuaRuntimeError("Lua frame exceeds stack");
    }
    if (co->size_ci<=count+1) luaD_reallocCI(co,count+2);
    std::copy(frames.begin(),frames.end(),co->base_ci);
    co->ci=co->base_ci+count;
    co->base=origin+t.base;
    co->savedpc=nullptr;
    co->status=LUA_YIELD;
}
} // namespace

void Bridge::PushThread(State* saved,unsigned depth,lua_State* target) {
    if (saved==&state) {
        lua_pushthread(L);
        return;
    }
    lua_State* co=target;
    if (co) {
        if (G(co)!=G(L) || co==L || co->ci!=co->base_ci || co->status || lua_gettop(co))
            throw LuaRuntimeError("expected an empty Lua thread");
        lua_pushthread(co);
        lua_xmove(co,L,1);
    } else {
        co=lua_newthread(L);
    }
    int index=lua_gettop(L);
    references.try_emplace(saved,L,index);
    if (saved->thread.onRead) {
        // Keep one native coroutine for both a nested LuaObject and a
        // task wrapper. Its frames require the entire stack and globals.
        *saved->thread.onRead=[this,saved,co] {
            struct Restore {
                lua_State* L;
                int top;
                ~Restore() { lua_settop(L,top); }
            } restore{L,lua_gettop(L)};
            CheckSpace(0);
            if (!references.at(saved).Push() || lua_tothread(L,-1)!=co)
                throw LuaRuntimeError("missing Lua thread");
            FillThread(saved,0,co);
        };
        return;
    }
    FillThread(saved,depth,co);
}

void Bridge::FillThread(State* saved,unsigned depth,lua_State* co) {
    int index=lua_gettop(L);
    int top=int(saved->stack.size());
    if (top>LUAI_MAXCSTACK-260 || !lua_checkstack(co,top+260))
        throw LuaRuntimeError("Lua thread stack exceeds limit");
    for (auto item:saved->stack) {
        Push(item,depth+1);
        lua_xmove(L,co,1);
        if (item.tag==Value::Boolean) setbvalue(co->top-1,item.boolean);
    }
    Push(saved->thread.globals,depth+1);
    if (!lua_istable(L,-1) || !lua_setfenv(L,index))
        throw LuaRuntimeError("invalid Lua thread globals");
    RestoreFrames(co,*saved);
    co->korecapacity=int(saved->thread.capacity);
    std::unordered_set<UpValue*> seen;
    for (auto [slot,cell]:saved->thread.open) {
        if (slot<0 || slot>=top || !seen.insert(cell).second)
            throw LuaRuntimeError("invalid open Lua cell");
        auto* uv=luaF_findupval(co,co->stack+1+slot);
        restoredCells[cell]=uv;
        auto range=cellUsers.equal_range(cell);
        for (auto it=range.first;it!=range.second;++it) {
            auto* fn=static_cast<Closure*>(it->second.first);
            fn->l.upvals[it->second.second]=uv;
            luaC_objbarrier(L,fn,uv);
        }
    }
}
} // namespace Moho::Kore::detail
