#include "../adapters_fixture.h"
#include "display_fixture.h"

using namespace display32;
struct Mode9 { U vf,width,height,refresh; };
struct Adapter9 { U vf,vendorId,deviceId; String driver,deviceName,description; List<Mode9> modes; };
struct Output10 { U index; IDXGIOutput* output; DXGI_OUTPUT_DESC desc; List<DXGI_MODE_DESC> modes; };
struct Adapter10 { U vf; IDXGIAdapter* adapter; DXGI_ADAPTER_DESC desc; List<Output10> outputs; };
static_assert(sizeof(Adapter9)==0x70 && sizeof(Output10)==0x74 && sizeof(Adapter10)==0x13c);

static void Test9(U heads,U primary) {
    U dev[0xe4/4]{0x13a71d4};
    dev[0x98/4]=P(&d3d);
    auto& messages=*reinterpret_cast<List<String>*>(dev+0x3c/4);
    auto& list=*reinterpret_cast<List<Adapter9>*>(dev+0x4c/4);
    Context32 c{};
    c.adapter=primary;
    c.heads.Allocate(heads);
    Call(0xb9db10,{},{P(dev)});
    Call(0xb9de50,{0,0,0,0,P(dev),P(&c)});
    Dump9(list,messages);
    List<DisplayMode> modes{};
    modes.Set({{11,22,33}});
    for (U i=0;i<=count;++i) {
        Call(0xb9bc80,{0,P(dev)},{P(&modes),i});
        DumpModes(modes);
    }
    std::free(modes.first);
    std::free(c.heads.first);
    for (auto& s:messages) Call(0x4034a0,{0,P(&s)});
    std::free(messages.first);
    Call(0xb9fde0,{P(&list)});
}
static void Test10() {
    Output10 o{};
    Check(Call(0xbad5a0,{0,P(outputs+seed%12)},{P(&o),seed})==P(&o));
    Check(o.index==seed && o.output==outputs+seed%12 && o.modes.size()==0);
    floats::Print(o.desc.DesktopCoordinates);
    Call(0xbad600,{0,0,0,0,P(&o)});
    U dev[0x13c/4]{0x13a79b4};
    dev[0xd0/4]=P(&factory);
    auto& list=*reinterpret_cast<List<Adapter10>*>(dev+0xa8/4);
    Call(0xbb2610,{0,0,0,0,P(dev)});
    DumpAdapters(list);
    List<DisplayMode> modes{};
    modes.Set({{11,22,33}});
    Call(0xbb05c0,{0,P(dev)},{P(&modes),0});
    DumpModes(modes);
    std::free(modes.first);
    closing=true;
    for (auto& a:list) {
        Call(0xbad980,{0,0,0,0,P(&a)});
        Call(0xbad980,{0,0,0,0,P(&a)});
        Check(!a.adapter);
        for (auto& o:a.outputs) Check(!o.output);
        Call(0xbad710,{0,P(&a)});
    }
    std::free(list.first);
    // On a failed EnumOutputs, x86 destroys the vectors without releasing
    // the adapter or its preceding output interfaces.
    U dropped=invalid<count ? (1u<<(invalid+16)) | (((1u<<(Hash(invalid)%4))-1)<<(3*invalid)) : 0;
    Check((acquired^releases)==dropped);
}
#include "../adapters_script.inc"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    U src[]={0x13a6f14,0x13a6ed4,0x13a6e90};
    for (U i=0;i<3;++i)
        reinterpret_cast<String*>(0x152b6dc)[i].Set(reinterpret_cast<const char*>(src[i]));
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
