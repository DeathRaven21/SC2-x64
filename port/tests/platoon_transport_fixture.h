#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace ptransport {
using U=std::uint32_t;
constexpr int actors=16;
struct Point { float x,y,z; };
struct Case {
    U t;
    bool Pool() const { return t%11!=0; }
    int Count() const { return t%8==0 ? 16:6+int(t%8); }
    U Ordinal(int i) const { return 40+i; }
    bool Transport(int i) const { return (t*17+i*3)%7<5; }
    bool Experimental(int i) const { return (t*3+i*7)%11<3; }
    bool Gate(int i) const { return t%8==0 || (t*19+i*7)%5<2; }
    bool HasTransport(int i) const { return (t+i*7)%6!=4; }
    bool Dead(int i) const { return (t+i*7)%19==2; }
    int Slots(int i) const { return int((t+i*13)%17)-2; }
    int Size(int i) const { return int((t+i*3)%29)-1; }
    U Tick() const { return t%12==2?0xffffffffu:88+t*3; }
    U Last(int i) const {
        U values[]{0,Tick(),Tick()-50,Tick()-1,Tick()+2,0xffffffffu,0x01000011u,1};
        return values[(i+t)%8];
    }
    float Cooldown(int i) const { return int((t+3*i)%30-4)*.375f; }
    float Range(int i) const { return float((t*13+i*3)%18); }
    Point Place(int i) const { return {float(i*3),float(7*i),float((t+i*7)%16)}; }
};
template<class Driver> int Cases(int n) {
    for (U i=0;i<U(n);++i) {
        Case c{i};
        Driver d(c);
        std::printf("%u ",i);
        for (int k=-1;k<6;++k) std::printf("%d ",d.Slots(k));
        std::printf("%d ",int(d.Can()));
        for (int j=0;j<8;++j) {
            Point p=c.Place((i+j*3)%actors);
            p.x+=j;p.y=-500.f;
            std::printf("%u ",d.Gate(p));
        }
        std::puts("");
    }
    return 0;
}
} // namespace ptransport
