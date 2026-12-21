#include "navwave_driver.h"
#include "../navdirections_fixture.h"
namespace navwave {
struct Directions32 : Original {
    U fields[7]{},dir=P(fields),path[2]{};
    explicit Directions32(const Search& d) : Original(d) { Write(r+0x20,d.extent); }
    ~Directions32() {
        std::free(reinterpret_cast<void*>(fields[6]));
        if (path[0]) std::free(reinterpret_cast<void*>(path[0]-4));
    }
    void Solve(const Search&) {
        int budget=40000;
        Out(Call(0xb49060,{},{w,P(&route.link),P(&budget)})&255);
    }
    void Lowest(U i) { Out(Call(0xb574e0,{i,w+0x34})); }
    void Build(Cell a,Cell b,Cell goal,B fill,bool full) {
        if (full) Call(0xb56630,{0,0,0,0,dir,height},{Pack(goal),width,Pack(a)});
        else Call(0xb565f0,{},{dir,Pack(goal),Pack(a),Pack(b)});
        Out(fields[0]);Out(fields[1]);Out(fields[2]);Out(fields[4]);Out(Byte(dir+20));
        auto bytes=reinterpret_cast<B*>(fields[6]);
        std::memset(bytes,fill,fields[1]);
        Call(0xb57940,{},{w+0x34,dir,Pack(goal)});
        Out(Byte(dir+20));
        std::fwrite(bytes,1,fields[1],stdout);
    }
    void Trace(Cell p,unsigned limit) {
        Out(Call(0xb56b90,{dir},{P(path),Pack(p),limit})&255);
        Out((path[1]-path[0])/4);
        for (U x=path[0];x!=path[1];x+=4) Out(Read(x));
    }
    void Name(B d) { std::fwrite(reinterpret_cast<void*>(Call(0xb568c0,{d})),1,2,stdout); }
};
} // namespace navwave
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navwave::Setup();
    return navwave::DirectionsRun<navwave::Directions32>(argc,argv);
}
