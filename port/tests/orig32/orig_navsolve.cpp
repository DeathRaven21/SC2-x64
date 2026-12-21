#include "navwave_driver.h"
#include "../navsolve_fixture.h"
namespace navwave {
struct Search32 : Original {
    explicit Search32(const Search& d) : Original(d) {
        grid.w=d.w;grid.h=d.h;grid.count=U(d.w)*d.h;
        grid.bytes=d.Data();
        Byte(r+0x19)=d.extent&1;
        Write(r+0x20,d.extent);
        for (U i=0;i<d.num;++i) route.Add(i+1,Pack(d.starts[i]));
        if (d.num) { Write(r+0x3c,Pack(d.lo));Write(r+0x40,Pack(d.hi)); }
    }
    bool Advance(int& budget,bool limit) {
        Byte(r+0x1d)=limit;
        return Call(0xb49060,{},{w,P(&route.link),P(&budget)})&255;
    }
    void Starts(U num) {
        for (U k=1;k<=num;++k) {
            U p=route.head[4];
            while (p!=P(route.head) && Read(p)!=k) p=Read(p+(k<Read(p)?12:20));
            Out(Read(p+8)&65535);
        }
    }
};
} // namespace navwave
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    return navwave::SearchRun<navwave::Search32>(argc,argv);
}
