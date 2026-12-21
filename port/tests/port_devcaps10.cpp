#include "devcaps10_fixture.h"

static void Apply(const DeviceContext& c) {
    Adapters10 list;
    for (U i=0;i<limit;++i) {
        list.emplace_back(adapters+i);
        list.back().outputs.emplace_back(0,nullptr).modes=Modes(i);
        list.back().outputs.emplace_back(1,nullptr).modes=Modes(i+1);
    }
    for (const auto& h : c.heads) DumpChain(SwapChainDesc10(h));
    std::vector<IDXGISwapChain*> swaps;
    CreateSwapChains10(&factory,&device,c,swaps);
    Check(swaps.size()==c.heads.size());
    for (auto* chain : swaps) DumpChainHandle(chain);
    recording=true;
    auto result=QueryDeviceCaps10(&device,list,c);
    DumpContext(result);
    DumpContext(c);
}
int main(int argc,char** argv) { return Run(argc>1 ? std::atoi(argv[1]) : 2000,Apply); }
