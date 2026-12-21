#include "adapters_fixture.h"

static void Test9(U heads,U primary) {
    Adapters9 list;
    Diagnostics messages;
    EnumerateAdapters9(&d3d,list,messages);
    DeviceContext c;
    c.heads.resize(heads); c.adapter=primary;
    ValidateHeads9(c,list,messages);
    Dump9(list,messages);
    std::vector<DisplayMode> modes{{11,22,33}};
    for (U i=0;i<=count;++i) {
        GetDisplayModes9(list,i,modes);
        DumpModes(modes);
    }
}
static void Test10() {
    AdapterD3D10::Output o(seed,outputs+seed%12);
    Check(o.index==seed && o.output==outputs+seed%12 && o.modes.empty());
    floats::Print(o.desc.DesktopCoordinates);
    Adapters10 list;
    EnumerateAdapters10(&factory,list);
    DumpAdapters(list);
    std::vector<DisplayMode> modes{{11,22,33}};
    GetDisplayModes10(list,0,modes);
    DumpModes(modes);
    closing=true;
    for (auto& a:list) {
        a.Reset(); a.Reset();
        Check(!a.adapter);
        for (auto& o:a.outputs) Check(!o.output);
    }
    Check(releases==acquired);
}
#include "adapters_script.inc"

int main(int argc,char** argv) {
    return Run(argc>1 ? std::atoi(argv[1]) : 100);
}
