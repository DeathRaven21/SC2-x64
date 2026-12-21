#include "orig32.h"
#include "../navplacement_fixture.h"

namespace navplacement {
struct Original {
    struct Grid {
        std::uint16_t w=width,h=height;
        U count=width*height;
        Cell origin{};
        const B* data;
        explicit Grid(const Input& q) : data(q.cost) {}
    } normal,alternate,region;
    U cost=P(&normal),alt=P(&alternate),reg=P(&region);
    U path[2][32]{},routes[2]{P(path[0]),P(path[1])},link[2]{P(routes),P(routes+1)},
        refs[2]{P(link),P(link+1)};
    U group[0xb0/4]{},handle=P(group),agent[0xe8/4]{},a=P(agent);
    void Set(U offset,U value) { std::memcpy(reinterpret_cast<void*>(a+offset),&value,4); }
    void Byte(U offset,U value) { *reinterpret_cast<B*>(a+offset)=B(value); }
    void LogAt(U offset,U size=4) {
        U v=0;
        std::memcpy(&v,reinterpret_cast<void*>(a+offset),size);
        Log(v);
    }
    explicit Original(const Trial& t):normal(t.q),alternate(t.alternate),region(t.regions) {
        Set(0xac,P(&cost));
        if (t.region) Set(0xb0,P(&reg));
        path[0][0x64/4]=path[1][0x64/4]=P(&alt);
        if (t.active==1) path[0][0x6c/4]=P(&reg);
        if (t.active==2 || t.active==3) path[1][0x6c/4]=P(&reg);
        if (t.active && t.active!=3) Set(0x78,P(refs));
        if (t.active>=2) Set(0x7c,P(refs+1));
        if (t.group) Set(0x44,P(&handle));
        group[1]=t.group>1 ? a:0;
        group[0x4c/4]=t.group==3;
        group[0x30/4]=Bits(t.distance);
        group[0x38/4]=Bits(t.angle);
        if (t.group==4) group[0x1c/4]=Pack(t.cell);
        Set(0x1d,Pack(t.old));
        Byte(0x18,t.flags);Byte(0xa0,t.skip);Byte(0xa8,t.flags);Byte(0xa9,5);
        Set(0xdc,Bits(99));Set(0x24,Bits(9));
    }
    void Run(const Trial& t) {
        auto r=Call(0xb37210,{0,0,a});
        Log(r==a+0x78?1:r==a+0x7c?2:0);
        Log(Call(0xb5a350,{P(t.direction)})&255);
        if (t.heading==0) Call(0xb35fe0,{P(t.direction),0,0,0,0,a});
        if (t.heading==1) Call(0xb36030,{0,0,0,0,a},{Bits(t.angle)});
        if (t.heading==2) Call(0xb36080,{P(t.direction),0,0,0,a});
        if (t.heading==3) Call(0xb360b0,{0,0,0,0,a},{Bits(t.angle)});
        LogAt(0x24);LogAt(0x2c);LogAt(0x30);LogAt(0x34);LogAt(0x38);
        LogAt(0x58);LogAt(0x5c);LogAt(0x56,1);
        if (t.which!=1)
            Call(0xb35fb0,{a,0,0,0,0,0,Bits(t.x),Bits(t.z),Bits(t.y)});
        if (t.which==0 || t.which==3) {
            if (t.which==3) Byte(0x18,t.flags);
            Log(Call(0xb454b0,{},{a,t.place})&255);
        } else Call(0xb35ed0,{0,0,0,0,0,a,Bits(t.x),0,Bits(t.y)},{Bits(t.z),t.keep});
        LogAt(0xc);LogAt(0x10);LogAt(0x14);
        LogAt(0x18,1);LogAt(0x19);LogAt(0x1d);
        LogAt(0x58);LogAt(0x5c);LogAt(0x56,1);
        LogAt(0x98);LogAt(0x9c);LogAt(0xa8,1);LogAt(0xa9,1);LogAt(0xdc);
        Log(group[5]);Log(group[6]);Log(group[7]);Log(group[9]);Log(group[10]);
    }
};
} // namespace navplacement
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    *reinterpret_cast<unsigned*>(0x18f8b20)=1;
    return navplacement::Run<navplacement::Original>(argc,argv);
}
