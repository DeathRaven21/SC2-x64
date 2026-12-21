#include "display_fixture.h"
using namespace display32;
struct Present { U values[14]; };
static void DumpPresent(const Present& p) {
    for (auto w : p.values) Word(w);
    std::puts("");
}
static void Check(const DeviceContext& input, unsigned key) {
    Context32 c{}, copy{}, empty{};
    c.Init(input.api);
    copy.Init(0);
    empty.Init(0);
    DumpContext(c);
    c.option08 = input.option08; c.adapter = input.adapter; c.vsync = input.vsync;
    c.supportsInstancing = input.supportsInstancing; c.supportsFloat16 = input.supportsFloat16;
    c.vertexProfile = input.vertexProfile; c.pixelProfile = input.pixelProfile;
    c.maxPrimitiveCount = input.maxPrimitiveCount; c.maxVertexIndex = input.maxVertexIndex;
    Head32 a{};
    Call(0xb95ac0,{},{P(&a)});
    DumpHead(a);
    for (const auto& h : input.heads) {
        Head32 b{};
        b.Init(h);
        DumpHead(b);
        b.Extra(h);
        if (Call(0xb96ab0,{P(&b),0,0,0,P(&a)}) != P(&a)) std::abort();
        Call(0xb95e00,{P(&a)},{P(&c)});
        if (Call(0xb95dc0,{P(&c)}) != c.heads.size()) std::abort();
        Call(0xb95c10,{0,P(&b)});
        if (c.heads.size() == 2) copy.Copy(c);
    }
    copy.Copy(c);
    DumpContext(copy);
    U device = 0x13a71d4; // call through the real D3D9 vtable's no-op check slot
    Present all[6]{};
    Call(0xb9f280,{},{P(&device),P(all),P(&copy)});
    for (unsigned i = 0; i < c.heads.size(); ++i) {
        auto h = Call(0xb95de0,{i,P(&c)});
        if (h != P(c.heads.first+i) || h != Call(0xb95df0,{i,P(&c)})) std::abort();
        std::printf("%u%u%u ",Call(0xb95ce0,{0,h})&255,Call(0xb95d40,{0,h})&255,Call(0xb95d10,{0,h,key})&255);
        Present p;
        std::memset(&p,0x7a,sizeof p);
        if (Call(0xb9f300,{0,P(&device),0,0,0,P(&p)},{P(&c),i}) != P(&p)) std::abort();
        DumpPresent(p);
        DumpPresent(all[i]);
    }
    c.Copy(empty);
    DumpContext(c);
    Call(0xb95c10,{0,P(&a)});
    empty.Destroy();
    copy.Destroy();
    c.Destroy();
}
#include "../display_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 3000);
}
