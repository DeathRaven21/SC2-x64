#include "navwave_driver.h"
#include "../navfilter_fixture.h"

namespace navfilter {
using namespace nav32;
// The image writes two shorts into 4-byte locals and then multiplies
// both full words. Supply fresh, zeroed stack space at this boundary.
__attribute__((naked)) static void ReadCost() {
    __asm__ volatile("push $0;push $0;push $0;push $0;push $0;add $20,%esp;"
                     "mov $0xb55630,%edx;jmp *%edx");
}
struct Original {
    Grid g{0,0,nullptr};
    ~Original() { std::free(const_cast<B*>(g.bytes)); }
    void Load(Trial& d) {
        if (d.file) Out(Call(0xb554b0,{},{P(&g),P("input.cost")})&255);
        else {
            U p=P(d.bytes.data()),stream[]{0,p,p,p+U(d.bytes.size())};
            Out(Call(P(reinterpret_cast<void*>(ReadCost)),{P(&g)},{P(stream)})&255);
            Out(stream[2]-p);
        }
    }
    void Dump() {
        Check(g.count==U(g.w)*g.h && g.count<=267*271);
        Out(g.w|(U(g.h)<<16));Out(g.count);Out(g.origin);
        if (!g.count) return;
        std::fwrite(g.bytes,1,g.count,stdout);
        for (unsigned z=1;z+1<g.h;++z)
            for (unsigned x=1;x+1<g.w;++x)
                Out(Call(0xb55790,{z*g.w+x,0,0,0,0,P(&g)}));
    }
    void Apply(const Trial& d) {
        Call(0xb54f90,{0,0,0,0,P(&g)},{d.passes,Bits(d.distance),Bits(d.scale),Bits(d.limit)});
    }
};
} // namespace navfilter
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    SetImport(0x10c5368,reinterpret_cast<void*>(SetFilePointerEx));
    SetImport(0x10c5558,reinterpret_cast<void*>(CreateFileW));
    SetImport(0x10c5514,reinterpret_cast<void*>(WriteFile));
    SetImport(0x10c5550,reinterpret_cast<void*>(ReadFile));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    navwave::Setup();
    return navfilter::Cases<navfilter::Original>(argc,argv);
}
