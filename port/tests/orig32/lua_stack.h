#pragma once
#include "orig32.h"
#include "../float_fixture.h"
#include <cstdarg>
#include <deque>
#include <vector>

// LuaPlus stack layout as used by 0x41af80. The slots hold 32-bit values.
// Preserve the game's lookup, number formatting and writeback logic, and
// replace just the VM's string interning.
namespace luastack32 {
using U=uint32_t;
struct Slot {
    U tag=0,value=0;
    static Slot Boolean(bool b) { return {1,U(b)}; }
    static Slot Number(float n) { return {3,floats::Bits(n)}; }
    const char* Text() const { return tag==4 ? reinterpret_cast<const char*>(value+8) : nullptr; }
};

struct Stack {
    U state[0x80/4]{};
    U wrapper[8]{};
    U global[0x138/4]{};
    U closure[13]{};
    Slot cells[65]{};
    std::deque<std::vector<U>> strings;

    Stack() {
        state[0]=P(global);
        state[0x20/4]=state[0x24/4]=P(cells+1);
        state[0x34/4]=state[0x3c/4]=5;
        state[0x7c/4]=P(wrapper);
        wrapper[7]=P(state);
        cells[0]={10,P(closure)};
        closure[0]=5;
    }
    Stack(const Stack&)=delete;
    Slot String(const char* bytes,std::size_t n) {
        auto& storage=strings.emplace_back(2+(n+4)/4);
        storage[0]=U(n);
        std::memcpy(storage.data()+2,bytes,n);
        return {4,P(storage.data())};
    }
    Slot String(const char* s) { return String(s,std::strlen(s)); }
    Slot& Item(int index) { return cells[index]; }
    void Upvalue(unsigned index,Slot value) {
        closure[3+2*index]=value.tag;
        closure[4+2*index]=value.value;
    }
    void Push(Slot value) {
        if (state[8]>=P(cells+65)) std::abort();
        *reinterpret_cast<Slot*>(state[8])=value;
        state[8]+=8;
    }
    int Top() const { return int(Call(0x41f670,{},{P(state)})); }
    void SetTop(int top) { Call(0x41aed0,{},{P(state),U(top)}); }
    int Invoke(U entry) { return int(Call(entry,{},{P(state)})); }
};

inline U __cdecl Intern(Stack* s,const char* text,U size) { return s->String(text,size).value; }
inline void PrepareStack() {
    HookJump(0xed5d30,reinterpret_cast<void*>(Intern));
}
} // namespace luastack32
