#pragma once
#include "unit_runtime.h"
#include "economy.h"
#include "ref_view.h"
#include "../ability_modifiers_fixture.h"

namespace modifiers {
using bvser32::Word;
inline unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
void Literal(U p,const char* s) {
    U n=std::strlen(s);
    Word(p+20)=n;Word(p+24)=n<16?15:n;
    if (n<16) std::memcpy(reinterpret_cast<char*>(p+4),s,n+1);
    else Word(p+4)=P(s);
}
struct Army {
    U* table;
    U stats[11]{},brain[62]{},economy[33]{},sim[0x940/4]{},armies[1];
    static U __thiscall GetStats(Army* a) { return P(a->stats); }
    static U __thiscall GetBrain(Army* a) { Show(0xb0); return P(a->brain); }
    static U __thiscall GetEconomy(Army* a) { Show(0xe0); return P(a->economy); }
    static void __stdcall Record(U expected,const U* values,U unit) {
        Check(expected==unit);
        Show(0xc0);
        for (int i=0;i<3;++i) Show(values[i]);
    }
    Army() {
        static U methods[22]{};
        methods[7]=P(reinterpret_cast<void*>(GetBrain));
        methods[9]=P(reinterpret_cast<void*>(GetEconomy));
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        table=methods;
        armies[0]=P(this);
        sim[0x938/4]=P(armies);sim[0x93c/4]=P(armies+1);
        economy[0]=P(sim);
        Check(Call(0x80ae40,{},{P(stats),0})==P(stats));
    }
    ~Army() {
        Call(0x8119a0,{0,0,0,0,P(stats)+0x20});
        Call(0x80af00,{P(stats)+0x14});
        Call(0x80aed0,{0,0,0,0,P(stats)});
    }
};
} // namespace modifiers
