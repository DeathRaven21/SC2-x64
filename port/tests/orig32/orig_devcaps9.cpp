#include "../devcaps9_fixture.h"
#include "display_fixture.h"
#include "classic_locale.h"
using namespace display32;

struct Mode9 { U vf,width,height,refresh; };
struct Adapter9 { U vf,vendorId,deviceId; String driver,deviceName,description; List<Mode9> modes; };
static_assert(sizeof(Adapter9)==0x70);

static void Apply(const DeviceContext& input,const Adapters9& adapters) {
    Context32 c{};
    c.Init(input.api);
    c.option08=input.option08; c.adapter=input.adapter; c.vsync=input.vsync;
    c.supportsInstancing=input.supportsInstancing; c.supportsFloat16=input.supportsFloat16;
    c.vertexProfile=input.vertexProfile; c.pixelProfile=input.pixelProfile;
    c.maxPrimitiveCount=input.maxPrimitiveCount; c.maxVertexIndex=input.maxVertexIndex;
    c.heads.Allocate(input.HeadCount());
    for (U i=0;i<c.heads.size();++i) {
        auto& h=c.heads.first[i];
        h.Init(input.heads[i]); h.Extra(input.heads[i]);
    }

    U dev[0xe4/4]{0x13a71d4};
    dev[0x98/4]=P(&api);
    dev[0x9c/4]=P(&device);
    auto& messages=*reinterpret_cast<List<String>*>(dev+0x3c/4);
    auto& list=*reinterpret_cast<List<Adapter9>*>(dev+0x4c/4);
    auto& result=*reinterpret_cast<Context32*>(dev+0x5c/4);
    result.Init(0);
    list.Allocate(U(adapters.size()));
    for (U i=0;i<list.size();++i) {
        auto& a=list.first[i];
        const auto& src=adapters[i];
        a.vendorId=src.vendorId;
        a.deviceId=src.deviceId;
        a.modes.Allocate(U(src.modes.size()));
        for (U j=0;j<a.modes.size();++j) {
            auto& m=src.modes[j];
            a.modes.first[j]={0,m.width,m.height,m.refresh};
        }
    }
    Call(0xb9ded0,{},{P(dev),P(&c)});
    DumpContext(result); DumpContext(c);
    for (auto& s : messages) {
        std::puts(s.c_str());
        Call(0x4034a0,{0,P(&s)});
    }
    std::free(messages.first);
    for (auto& a : list) std::free(a.modes.first);
    std::free(list.first);
    result.Destroy(); c.Destroy();
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    SetImport(0x10c5a90,reinterpret_cast<void*>(VertexName));
    SetImport(0x10c5a8c,reinterpret_cast<void*>(PixelName));
    const U texts[]{0x13a6ed4,0x13a6e90,0x13a6e68,0x13a6e34,0x13a6df0,0x13a6db8};
    auto* diagnostics=reinterpret_cast<String*>(0x152b6f8);
    for (U i=0;i<6;++i) diagnostics[i].Set(reinterpret_cast<const char*>(texts[i]));
    Head32 scratch{};
    scratch.Init(Head{});
    Check(Call(0x436fb0,{0,P(&scratch)},{0})==P(&scratch));
    int result=Run(argc>1 ? std::atoi(argv[1]) : 2000,Apply);
    Call(0x10bfaa0); // profile tables normally released via atexit
    Call(0x10bfac0);
    for (U i=0;i<6;++i) Call(0x4034a0,{0,P(diagnostics+i)});
    return result;
}
