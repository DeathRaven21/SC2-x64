#pragma once
#include "float_fixture.h"
#include <windows.h>

namespace viewportfocus {
using U=unsigned;
inline void Ensure(bool ok) { if (!ok) std::abort(); }
inline HWND WINAPI Focus(HWND window) {
    std::putchar('F');
    floats::Print(U(reinterpret_cast<std::uintptr_t>(window)));
    return nullptr;
}
struct Trial {
    U id;
    bool device=id%5!=1,enabled=(id&1)!=0;
    U heads=id%3+1;
    U Window(U head) const { return (id+head)%7?id*8191u+head+1:0; }
};
template<class Host> int Run(int argc,char** argv) {
    Host host;
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        host.Setup(Trial{i});
        host.Send(i&1);
        host.Send(1-(i&1));
        std::putchar('\n');
    }
    return 0;
}
} // namespace viewportfocus