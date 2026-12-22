#include "calendar.h"
#include "../float_fixture.h"
namespace {
unsigned stream[625],clockTicks;
unsigned __stdcall Millis() { return clockTicks; }
int __cdecl Ignore(void*) { return 0; }
void Seed(int64_t seconds,unsigned ticks,unsigned seed) {
    calendar32::fileTime=116444736000000000ULL+uint64_t(seconds)*10000000;
    clockTicks=ticks;
    Call(0x10630c0);
    Call(0x411580,{seed,0,P(stream)});
}
double Local(float a,float b) { return CallF(0x50f390,{0,0,P(stream)},{floats::Bits(a),floats::Bits(b)}); }
float Shared(float a,float b) {
    return floats::FromBits(CallSSE(0x50f3c0,{},{floats::Bits(a),floats::Bits(b)}));
}
unsigned Next() { return Call(0x537600); }
unsigned Integer(unsigned high) { return Call(0xa31570,{},{high}); }
unsigned Integer(unsigned low,unsigned high) { return Call(0xac15d0,{high,0,0,0,0,low}); }
unsigned Bit() { return Call(0x537670); }
#include "../sharedrandom_script.inc"
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    calendar32::Prepare();
    SetImport(0x10c55a8,reinterpret_cast<void*>(Millis));
    HookJump(0xefdfec,reinterpret_cast<void*>(Ignore));
    int result=Run(argc>1 ? std::atoi(argv[1]) : 16384);
    Call(0x1098fb0);
    return result;
}
