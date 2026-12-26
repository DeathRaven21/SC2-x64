#pragma once
// The native player can also be built for Win32. Only an original-PC
// fixture needs the binary comparison harness on that target.
// Typed fixture data produced by blueprint_data.py. This format contains
// strings, finite numbers, booleans and literal tables, never Lua source.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
extern "C" {
#include <lua.h>
}
#else
#include "orig32/orig32.h"
#endif

namespace bpdata {
constexpr unsigned MaxBytes=16u<<20;
constexpr unsigned MaxDepth=16;

inline void Check(bool ok) {
    if (!ok) throw std::runtime_error("invalid blueprint fixture");
}

#if defined(_WIN64) || defined(SC2_PORT_RUNTIME)
using State=lua_State*;
struct Stack {
    State state;
    int Top() const { return lua_gettop(state); }
    void Reserve() { Check(lua_checkstack(state,2*MaxDepth+3)); }
    void Pop(int n) { lua_pop(state,n); }
    void String(std::string_view s) { lua_pushlstring(state,s.data(),s.size()); }
    void Number(float n) { lua_pushnumber(state,n); }
    void Boolean(bool b) { lua_pushboolean(state,b); }
    void Table() { lua_newtable(state); }
    void Set() { lua_rawset(state,-3); }
};
#else
using State=uint32_t;
struct Stack {
    State state;
    int Top() const { return int(Call(0x41f670,{},{state})); }
    void Reserve() {
        // The bounded reader keeps the parent and key at each level.
        // LuaPlus has top at +0x20 and the end of the stack at +0x28.
        auto* vm=reinterpret_cast<const uint32_t*>(state);
        Check(Top()==0 && vm[10]>=vm[8] && (vm[10]-vm[8])/8>=2*MaxDepth+3);
    }
    void Pop(int n) { Call(0x426690,{},{state,uint32_t(n)}); }
    void String(std::string_view s) { Call(0xecf8b0,{},{state,P(s.data()),uint32_t(s.size())}); }
    void Number(float n) {
        uint32_t bits;
        std::memcpy(&bits,&n,4);
        Call(0x50df20,{},{state,bits});
    }
    void Boolean(bool b) { Call(0x41fe80,{},{state,uint32_t(b)}); }
    void Table() { Call(0xecfeb0,{},{state,0,0}); }
    void Set() { Call(0x4709a0,{},{state,uint32_t(-3)}); }
};
#endif

class Reader {
    Stack stack;
    std::string_view input;
    template<class T> T Scalar() {
        T value;
        Check(input.size()>=sizeof(value));
        std::memcpy(&value,input.data(),sizeof(value));
        input.remove_prefix(sizeof(value));
        return value;
    }
    std::string_view String() {
        auto n=Scalar<uint32_t>();
        Check(input.size()>=n);
        auto s=input.substr(0,n);
        input.remove_prefix(n);
        return s;
    }
    void Value(unsigned depth,bool key=false) {
        Check(depth<=MaxDepth);
        auto tag=Scalar<uint8_t>();
        Check(depth || tag==5);
        Check(!key || tag==1 || tag==2);
        switch (tag) {
        case 1: stack.String(String()); break;
        case 2: {
            auto n=Scalar<float>();
            Check(std::isfinite(n));
            stack.Number(n);
            break;
        }
        case 3: case 4: stack.Boolean(tag==3); break;
        case 5: {
            auto count=Scalar<uint32_t>();
            Check(count<=200000);
            stack.Table();
            for (uint32_t i=0;i<count;++i) {
                Value(depth+1,true);
                Value(depth+1);
                stack.Set();
            }
            break;
        }
        default: Check(false);
        }
    }
public:
    Reader(State state,std::string_view payload) : stack{state},input(payload) {}
    void Push(std::string& path,std::string& kind) {
        stack.Reserve();
        const int top=stack.Top();
        try {
            path=String();
            kind=String();
            Value(0);
            Check(input.empty() && stack.Top()==top+1);
        } catch (...) {
            stack.Pop(stack.Top()-top);
            throw;
        }
    }
};

// Push one literal table to the empty stack. Return false at clean EOF.
inline bool Read(FILE* file,State state,std::string& path,std::string& kind) {
    uint32_t size=0;
    auto bytes=std::fread(&size,1,4,file);
    if (!bytes && std::feof(file)) return false;
    Check(bytes==4 && size && size<=MaxBytes);
    std::string payload(size,'\0');
    Check(std::fread(payload.data(),1,size,file)==size);
    Reader(state,payload).Push(path,kind);
    return true;
}
} // namespace bpdata
