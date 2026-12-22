#pragma once
#include "gsmoptions_fixture.h"
#include <cstring>

namespace scgameowner {
using gsmoptions::Check;
using gsmoptions::U;
constexpr auto setup=R"lua(
function LOC(key)
    assert(key=="<LOC order_0014>Launching")
    if compact then return "Start" end
    return "Loading the selected scenario"
end
)lua";
inline long long ticks;
inline bool visible;
inline long long Ticks() { return ++ticks; }
inline void Show(const char* message,bool waiting,bool pause) {
    std::printf(" [%s]%u%u",message,U(waiting),U(pause));
    visible=true;
}
inline void Toggle(bool value) {
    std::printf(" hide%u",U(value));
    visible=value;
}
inline void State(bool launching,float countdown) {
    U bits;
    std::memcpy(&bits,&countdown,4);
    std::printf(" %u.%08x.%u",U(launching),bits,U(visible));
}

template<class Test> int Run(int argc,char** argv) {
    Test view;
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<count;++i) {
        ticks=(1ll<<34)+i;
        visible=(i&1)!=0;
        view.Start(i);
        auto text=view.Options((i&2)!=0);
        U a=i*0x92592581u,b=i%7?~a:a;
        bool less=view.Less(a,b);
        Check(less==(a<b));
        std::printf("%u %s %u",i,text.c_str(),U(less));
        view.Dump();
        if (i&4) view.ShowLaunching();
        view.Begin();
        view.Dump();
        visible=(i&8)!=0;
        view.ShowLaunching();
        view.Dump();
        view.Cancel();
        view.Cancel();
        view.Dump();
        view.Stop(i);
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgameowner
