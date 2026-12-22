#include "navigation_agent.h"
#include "../navcrop_fixture.h"

namespace navcrop {
using namespace nav32;
struct Original {
    Grid full;
    Route route;
    U r=P(route.path);
    explicit Original(const Input& d):full(width,height,d.cost,Pack(d.origin)) {
        Write(r+0x60,P(full.owner));Write(r+0x64,P(full.owner));
        Write(r+0x34,Pack(d.low));Write(r+0x38,Pack(d.high));
        Byte(r+0x18)=d.limit;
    }
    ~Original() {
        if (Read(r+0x64)!=P(full.owner)) Call(0xb37ed0,{0,0,0,0,0,Read(r+0x64)});
    }
    void Line(Cell a,Cell b) {
        Out(Call(0xb4a570,{0,0,0,0,0,P(&full)},{Pack(a),Pack(b)})&255);
    }
    void Crop(U op,Cell a,Cell b,U margin) {
        U x=U(a.x),z=U(a.z),x2=U(b.x),z2=U(b.z);
        switch (op) {
        case 0: Call(0xb4b110,{0,x,z},{r,x2,z2,margin});break;
        case 1: Call(0xb4b300,{},{r,Pack(a),Pack(b),margin});break;
        case 2: Call(0xb4e480,{margin,z2},{P(&route.link),x,z,x2});break;
        case 3: Call(0xb4e4a0,{margin},{P(&route.link),Pack(a),Pack(b)});break;
        }
    }
    void Goal(Cell p) {
        U start=0;
        float goal[]{float(p.x),float(p.z)};
        Out(Call(0xb4a920,{P(goal)},{r,P(&start),0})&255);
    }
    void Dump() {
        U q=Read(Read(r+0x64));
        GridData(Read(q),Read(q+8),reinterpret_cast<B*>(Read(q+12)),
                 Read(q+4),Byte(r+0x18),q==P(&full));
    }
};
} // namespace navcrop
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navcrop::Run<navcrop::Original>(argc,argv);
}
