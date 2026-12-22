#include "navigation_agent.h"
#include "../navslotfit_fixture.h"
namespace navslotfit {
using namespace nav32;
struct Original {
    U group[0xb0/4]{},g=P(group),slots[count+1][16]{};
    Grid costs;
    explicit Original(const Trial& d) : costs(width,height,d.cost) {
        if (d.grid) Write(g+0x10,P(costs.owner));
        Write(g+0x14,Bits(d.p.x+.25f));Write(g+0x18,Bits(d.p.z+.5f));
        Write(g+0x1c,Pack(d.p));Byte(g+0x2c)=d.limit;
        Write(g+0x34,Bits(d.heading));Write(g+0x50,Bits(d.gap));
        Byte(g+0x54)=d.rows;Write(g+0x58,Bits(d.span));Write(g+0x68,Bits(d.shift));
        Write(g+0x6d,Pack(d.a));Write(g+0x71,Pack(d.b));
        Write(g+0x84,P(slots));Write(g+0x88,P(slots+d.n+1));
        slots[0][14]=d.n?1:0;slots[0][15]=d.n;
        for (U j=1;j<=d.n;++j) {
            auto& p=slots[j];
            p[3]=Bits(d.offsets[j-1][0]);p[4]=Bits(d.offsets[j-1][1]);
            p[5]=Bits(13);p[6]=Bits(17);p[13]=((d.seed+j)&255)<<8;
            p[14]=j==d.n?0:j+1;p[15]=j-1;
        }
    }
    void Check(const Trial& d) {
        float pivot[]{d.shift,d.gap};
        for (U j=1;j<=d.n;++j) {
            U point[]{slots[j][3],slots[j][4],Bits(17)};
            Call(0xb38050,{0,0,0,0,P(point),P(point)},{Bits(d.heading)});
            Out(point[0]);Out(point[1]);
            Out(CallSSE(0xb3ca30,{0,0,0,0,0,0,point[0],point[1]}));
            Call(0xb3d7c0,{0,0,0,0,P(point),P(pivot)},{Bits(d.heading)});
            Out(point[0]);Out(point[1]);Out(point[2]);
            Out(Call(0xb38100,{P(slots[j])},{g})&255);
            Out(slots[j][9]);Out(slots[j][10]);
        }
    }
    void Place(bool force) {
        Out(Call(0xb38cd0,{},{g,U(force)})&255);
        Out(Read(g+0x6d));Out(Read(g+0x71));
        for (U j=slots[0][14];j;j=slots[j][14]) {
            auto& p=slots[j];
            Out(p[5]);Out(p[6]);Out(p[9]);Out(p[10]);Out(Byte(P(p)+0x35));
        }
    }
};
} // namespace navslotfit
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    Call(0x108f1a0);Call(0x108f1c0);
    return navslotfit::Run<navslotfit::Original>(argc,argv);
}
