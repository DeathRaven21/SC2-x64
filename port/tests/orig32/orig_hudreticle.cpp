#include "script_state.h"
#include "statvalues.h"
#include "../hudreticle_fixture.h"

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    script32::State vm;
    if (vm.Run(hudreticle::source)) return 3;
    constexpr unsigned orders=0x18f3528;
    Call(0x46f8c0,{},{vm.Get(),P("orders")});
    Call(0x46f450,{0,orders},{P(vm.wrapper),~0u});
    Call(0x426690,{},{vm.Get(),1});
    int result=hudreticle::Run(argc,argv,[&](unsigned mask,const char* name) {
        stats32::Text text{};
        stats32::Init(text,name);
        bool match=Call(0xbcb8a0,{},{mask,P(&text)})&255;
        if (stats32::Take(text)!=name || vm.Top()) std::abort();
        return match;
    });
    Call(0x41f710,{0,orders});
    return result;
}
