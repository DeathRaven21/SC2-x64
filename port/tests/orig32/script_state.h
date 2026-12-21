#pragma once
#include "classic_locale.h"
#include <cstring>

// The offline loader omits startup, so initialize the C closure used by
// the LuaPlus parser explicitly. Keep only the base, string, table and
// math library entries. Use this fixture only for synthetic test chunks.
namespace script32 {
using U=uint32_t;

struct Runtime {
    ClassicLocale32 locale;
    Runtime() {
        Call(0x1098600);
        auto* table=reinterpret_cast<U*>(0x131f2f0);
        if (!table[8]) return; // already restricted in this image
        U index=0;
        for (U i:{0u,3u,4u,6u}) {
            table[index++]=table[2*i];
            table[index++]=table[2*i+1];
        }
        table[index]=0;
    }
    Runtime(const Runtime&)=delete;
    Runtime& operator=(const Runtime&)=delete;
};

inline int Load(U state,const char* script,const char* name) {
    return int(Call(0xed1d40,{},{state,P(script),U(std::strlen(script)),P(name)}));
}
inline int Run(U state,const char* script,const char* name) {
    if (int error=Load(state,script,name)) return error;
    return int(Call(0xececf0,{},{state,0,0,0}));
}

struct State {
    U wrapper[8]{};
    State() {
        Call(0x46fa80,{},{P(wrapper),4});
        if (Run("dofile=nil loadfile=nil")) std::abort();
    }
    ~State() { Call(0x46f760,{},{P(wrapper)}); }
    State(const State&)=delete;
    State& operator=(const State&)=delete;
    U Get() const { return wrapper[7]; }
    int Top() const { return int(Call(0x41f670,{},{Get()})); }
    int Run(const char* script,const char* name="@fixture") {
        return script32::Run(Get(),script,name);
    }
};
} // namespace script32
