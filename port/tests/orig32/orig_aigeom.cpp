#include "orig32.h"
#include "../aigeom_fixture.h"

// Capture the x87 return before either single- or double-precision rounding.
extern "C" long double __cdecl call_orig_extended(uint32_t,Regs*,const uint32_t*,uint32_t) __asm__("_call_orig");

namespace aigeom {
struct Original {
    static void Between(Vector3 a,Vector3 b) {
        float out[7]{};
        if (Call(0x651980,{P(&b),P(&a),0,0,P(out)})!=P(out)) std::abort();
        Print(out);
    }
    static long double GetTotal(Total* totals,unsigned index) {
        Regs regs{index,P(totals)};
        return call_orig_extended(0x651af0,&regs,nullptr,0);
    }
};
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return aigeom::Run<aigeom::Original>(argc>1 ? std::atoi(argv[1]) : 4096);
}
