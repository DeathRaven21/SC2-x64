#pragma once
#include "float_fixture.h"

namespace inputlua {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr char setup[]=R"(
actor = {}
function ready(self) return self.flag end
function health(self) return self.value end
function broken(self) error("failure") end
)";
template<class Driver> int Run(int count) {
    Driver d;
    for (U i=0;i<U(count);++i) {
        constexpr const char* values[]={"nil","false","0","1","'0'","13.25","-4.5","'22.75'","{}","true"};
        const char* predicate=i%7==0 ? "nil" : i%5==0 ? "false" : "ready";
        const char* shield=i%9==0 ? "nil" : i%6==0 ? "false" : "health";
        char text[192]{};
        std::snprintf(text,sizeof text,"actor.IsReady=%s actor.GetShieldHealth=%s actor.flag=%s actor.value=%s",
                      predicate,shield,values[i%10],values[(i/10)%10]);
        d.Execute(text);
        d.Release(i%3);
        const bool ready=d.Ready();
        float health=d.Health();
        std::printf("%u %08x\n",U(ready),floats::Bits(health));
        d.Clean();
    }
    d.CheckFailure();
    return 0;
}
} // namespace inputlua
