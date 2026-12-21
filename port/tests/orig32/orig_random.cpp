#include "orig32.h"
#include "../float_fixture.h"

static uint32_t ticks = 0x12345678;
static uint32_t __stdcall TickCount() { return ticks; }
static uint32_t instance[627];

static void Seed(uint32_t seed) { Call(0xb92410,{seed,P(instance)}); }
static void Reseed() { Call(0xb8e440,{},{P(instance)}); }
static void Unseeded() { instance[626] = 0xffffffffu; }
static void Snapshot(bool tls) {
    uint32_t address = tls ? Call(0xb8e460) : P(instance);
    uint32_t state[625], cursor, remaining;
    auto base = reinterpret_cast<const unsigned char*>(address);
    std::memcpy(state,base,sizeof state);
    std::memcpy(&cursor,base+0x9c4,4);
    std::memcpy(&remaining,base+0x9c8,4);
    floats::Print(state);
    floats::Print(cursor ? (cursor-address)/4 : 0u);
    floats::Print(remaining);
    putchar('\n');
}
static uint32_t Draw(bool tls, int variant) {
    static const uint32_t local[] = {0xb8e670,0xb8e680,0xb8e7c0};
    return tls ? Call(0xb8e5d0+16*variant) : Call(local[variant],{P(instance)});
}
static uint32_t Bit(bool tls) { return tls ? Call(0xb8e5c0) : Call(0xb8e660,{P(instance)}); }
static uint32_t Integer(bool tls, bool one, uint32_t lo, uint32_t hi, int alt) {
    if (one) return Call((tls ? 0xb8e540 : 0xb8e740)+alt*32,{P(instance)},{hi});
    if (tls) return Call(0xb8e580+alt*32,{hi,0,0,0,0,lo});
    return Call(0xb8e780+alt*32,{P(instance),hi,0,0,0,lo});
}
static double Real(bool tls, int op, float a, float b) {
    static const uint32_t global[] = {0xb8e600,0xb8e630,0xb8e4d0,0xb8e500};
    static const uint32_t local[] = {0xb8e690,0xb8e6b0,0xb8e6d0,0xb8e700};
    return CallF(tls ? global[op] : local[op],{P(instance)},{floats::Bits(a),floats::Bits(b)});
}
static uint32_t Lcg(uint32_t& x) { return Call(0xb925a0,{0,P(&x)}); }
#include "../random_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv)) || !OrigTlsBlock()) return 2;
    SetImport(0x10c55a8,reinterpret_cast<void*>(TickCount));
    HookJump(0xf06600,reinterpret_cast<void*>(std::memset));
    if (Call(0xb8e400,{0,0,0,0,P(instance)}) != P(instance)) return 3;
    return Run(argc > 1 ? atoi(argv[1]) : 50000);
}
