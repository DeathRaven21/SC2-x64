#include "orig32.h"
#include "../input_fixture.h"

struct Pad32 {
    uint32_t vf;
    State current, previous;
    uint32_t parameters[3], index;
    PacketXI packet;
    VibrationXI vibration;
};
struct Context32 {
    uint32_t vf, api, proxy;
    Pad32** first;
    Pad32** end;
    Pad32** cap;
};
struct Device32 { uint32_t vf, status; Context32 context; };
static_assert(sizeof(Pad32) == 0x78 && sizeof(Context32) == 24 && sizeof(Device32) == 32);
static Device32* device;
static Pad32* probes[7];
static Pad32* saved[4];

static uint32_t __stdcall Read(uint32_t i, PacketXI* p) { return ReadInput(i,p); }
static uint32_t __stdcall Write(uint32_t i, VibrationXI* v) { return WriteInput(i,v); }
static void __cdecl ObserveFree(void* p) {
    if (p) {
        for (unsigned i = 0; i < 7; ++i) if (probes[i] == p) {
            Released(i+1);
            probes[i] = nullptr;
        }
        for (auto& q : saved) if (p == q) q = nullptr;
    }
    std::free(p);
}
static void ContextTest() {
    uint32_t vf = 0;
    if (Call(0xb938d0,{0,P(&vf)}) != P(&vf) || vf != 0x13a6c44) std::abort();
    vf = 0;
    Call(0xb938c0,{0,P(&vf)});
    if (vf != 0x13a6c44) std::abort();
    Context32 a{}, empty{}, b{}, c{};
    Call(0xb94050,{0,P(&a)},{1});
    Call(0xb93820,{0,P(&empty)});
    for (unsigned i = 0; i < 7; ++i) {
        auto p = probes[i] = static_cast<Pad32*>(std::calloc(1,sizeof(Pad32)));
        Call(0xb93ac0,{0,P(p)});
        p->vf = 0x13a6c7c;
        Call(0xb94140,{0,P(&a)},{P(p)});
    }
    if (Call(0xb937c0,{0,P(&b)},{P(&a)}) != P(&b)) std::abort();
    Call(0xb93820,{0,P(&c)});
    if (Call(0xb937f0,{0,P(&c)},{P(&b)}) != P(&c)) std::abort();
    auto count = Call(0xb94110,{0,P(&c)});
    std::printf("%u %u %u ",empty.api,c.api,count);
    for (unsigned i = 0; i < count; ++i) {
        auto p = Call(0xb94120,{0,P(&a)},{i});
        auto q = Call(0xb94130,{0,P(&a)},{i});
        std::printf("%d%d",p == P(b.first[i]),q == P(c.first[i]));
    }
    // Raw pointer copies in the original would double-delete the controllers.
    Call(0xb937f0,{0,P(&b)},{P(&empty)});
    Call(0xb937f0,{0,P(&c)},{P(&empty)});
    Call(0xb93840,{0,P(&c)},{0});
    Call(0xb93860,{0,P(&b)},{0});
    Call(0xb94070,{0,P(&empty)});
    Call(0xb94070,{0,P(&a)});
    if (a.first || a.end || a.cap || a.vf != 0x13a6c3c) std::abort();
}
// DeviceXI resets the pointer vector before destroying its context. Track and
// retire any remaining allocations after the original device has been destroyed.
static void SaveControllers() {
    if (device) for (unsigned j = 0; j < 4; ++j) saved[j] = device->context.first[j];
}
static void RetireControllers() {
    for (auto& p : saved) if (p) Call(0xb952b0,{0,P(p)},{1});
}
static bool Start(unsigned api) {
    Context32 ctx{};
    Call(0xb94050,{0,P(&ctx)},{api});
    SaveControllers();
    device = reinterpret_cast<Device32*>(Call(0xb94190,{},{P(&ctx)}));
    RetireControllers();
    if (P(device) != Call(0xb94270) || bool(device) != bool(Call(0xb94260) & 255)) std::abort();
    if (device) {
        auto ctxAddr = Call(0xb95720,{0,P(device)});
        if (ctxAddr != P(&device->context) || device->vf != 0x13a6c8c) std::abort();
        std::printf("%u/%u/%u ",Call(0xb95730,{0,P(device)}),device->context.api,Call(0xb94110,{0,ctxAddr}));
    }
    Call(0xb94070,{0,P(&ctx)});
    return device;
}
static void Finish() {
    SaveControllers();
    Call(0xb94240);
    device = nullptr;
    RetireControllers();
    if (Call(0xb94270) || Call(0xb94260) & 255) std::abort();
}
static const State& Current(unsigned j) { return device->context.first[j]->current; }
static const State& Previous(unsigned j) { return device->context.first[j]->previous; }
static void Request(unsigned j, uint16_t l, uint16_t r) {
    Regs regs{0,P(device->context.first[j])};
    Call(0xb93c60,regs,{l});
    Call(0xb93c80,regs,{r});
}
static uint32_t Poll() { return Call(0xb95740,{0,P(device)}); }
static void Refresh() { Call(0xb957c0,{0,P(device)}); }
static void Vibrate() { Call(0xb95790,{0,0,0,0,P(device)}); }
#include "../input_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c59fc,reinterpret_cast<void*>(Read));
    SetImport(0x10c5a00,reinterpret_cast<void*>(Write));
    HookJump(0xbbc8a0,reinterpret_cast<void*>(ObserveFree));
    return Run(argc > 1 ? std::atoi(argv[1]) : 16384);
}
