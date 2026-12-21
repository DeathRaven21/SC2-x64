#pragma once
#include "blueprint_data.h"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace armyresearch {
using U=std::uint32_t;
inline void Verify(bool ok) { if (!ok) std::abort(); }
inline void Show(U n) { std::printf("%x ",n); }
inline constexpr const char* init=R"(
function import(path)
    assert(path=='/lua/sim/Research.lua')
    return {ResearchDefinitions=definitions}
end
function sample(index)
    definitions={}
    for k=1,index%16+1 do
        local description={CATS='fallback'..k}
        if k%5==0 then description.CATS=nil end
        if k%3==0 then
            description.Modifiers={
                {CATS='narrow'..k},
                [16]={CATS='joint'..k},
                [9]={},
                [4]={CATS='extra'..k},
            }
        elseif k%4==0 then description.Modifiers={} end
        definitions['ability-name-'..index..'-'..k]=description
    end
end
)";
inline U Ordinal(const char* text) {
    U value=0;
    for (const char* p=text;*p;++p) value=value*31+U(*p);
    std::printf("[%s] ",text);
    return 32+value%3;
}

template<class Driver> int Cases(int n) {
    Driver d;
    if (n==0) {
        auto* fp=std::fopen("armyresearch.bpdat","rb");
        Verify(fp!=nullptr);
        d.Data(fp);
        std::fclose(fp);
        d.Load();
        std::printf("definitions %u\n",d.Count());
        d.Describe();
        return 0;
    }
    U seed=0x1495cb2du;
    auto next=[&] { seed=1664525*seed+1013904223;return seed>>8; };
    for (int i=0;i<n;++i) {
        Show(i);
        d.Sample(i);
        d.Load();
        Verify(d.Count()==U(i%16+1));
        d.Describe();
        for (U j=0;j<35;++j) {
            U id=next()%(d.Count()+1);
            U mask=1u<<(next()%8);
            bool enable=bool(next()&1);
            U value=next();
            d.Update(id,mask,enable,value);
            if (j==7 || j==19) d.Swap();
        }
        d.Describe();
        d.Swap();
        d.Done();
        std::puts("");
    }
    return 0;
}
} // namespace armyresearch
