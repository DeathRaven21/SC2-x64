#include "navigation_agent.h"
#include "../navlayout_fixture.h"
namespace navlayout {
using namespace nav32;
struct Original {
    U group[0xb0/4]{},g=P(group),agents[capacity][24]{},params[capacity][16]{};
    U slots[capacity+1][16]{};
    void Rows(const Case& d) {
        Byte(g+10)=d.flags;Write(g+0x50,Bits(d.gap));
        Write(g+0x84,P(slots));Write(g+0x88,P(slots+d.count+1));
        slots[0][14]=1;slots[0][15]=d.count;
        for (U i=1;i<=d.count;++i) {
            auto& p=slots[i];p[0]=P(agents[i-1]);agents[i-1][2]=P(params[i-1]);
            auto& a=agents[i-1];a[0]=i;a[3]=Bits(d.x[i-1]);a[4]=Bits(d.z[i-1]);
            a[11]=Bits(d.dir[i-1]);a[12]=Bits(1);
            params[i-1][0]=Bits(d.sizes[i-1]*.5f);params[i-1][4]=Bits(d.speed[i-1]);
            p[1]=i;p[13]=0x600;
            p[2]=d.sizes[i-1];p[14]=i==d.count?0:i+1;p[15]=i-1;
        }
        Call(0xb382a0,{},{g});
        Write(g+0x14,Bits(d.leader[0]));Write(g+0x18,Bits(d.leader[1]));
        Write(g+0x24,Bits(d.forward[0]));Write(g+0x28,Bits(d.forward[1]));
        Write(g+0x30,Bits(d.travel));Write(g+0x34,Bits(d.angle));Byte(g+0x60)=d.motion;
        Call(0xb3f2a0,{0,0,0,0,0,g});
        Call(0xb388e0,{},{g});
        Out(Byte(g+0x75));Out(Read(g+0x76)&0xffff);Out(Read(g+0x78)&0xffff);
        Out(Byte(g+10));Out(Byte(g+0x54));Out(Read(g+0x58));Out(Read(g+0x5c));
        for (U i=1;i<=d.count;++i) {
            auto& p=slots[i];auto& a=agents[i-1];
            Out(Read(p[0]));Out(a[18]);Out(Byte(P(a)+0x4c));
            Out(p[9]);Out(p[10]);Out(p[7]);Out(p[8]);Out(p[11]);Out(Byte(P(p)+0x35));
            Out(Byte(P(p)+9));
            Out(p[3]);Out(p[4]);Out(p[5]);Out(p[6]);
        }
    }
};
} // namespace navlayout
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    nav32::Redirect();
    return navlayout::Run<navlayout::Original>(argc,argv);
}
