#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace porder {
using U=std::uint32_t;
constexpr int N=5;
inline U Bits(float v) { U u;std::memcpy(&u,&v,4);return u; }
inline void Value(U v) { std::printf("%x ",v); }
struct Point { float x,y,z; };
struct Trial {
    int t=0;
    bool Water() const { return t&2; }
    float Height() const { return float((t*7)%29)*.25f; }
    bool Joint() const { return t&1; }
    bool Clear() const { return t&4; }
    bool Carry() const { return t&8; }
    bool Form() const { return t&16; }
    U Kind() const { return t%9==8?6:1+t%6; }
    bool Dead(int j) const { return (t*11+j*7)%23==9; }
    bool Mobile(int j) const { return (t*5+j)%11!=4; }
    bool Allows(int j) const { return (t*3+j*7)%19!=5; }
    bool Carrier(int j) const { return (t*7+j)%4==2; }
    U Squad(int j) const { return 1+(j+(t*13)%7)%5; }
    int Size() const { return t%13==0 ? 0:t%9==2 ? 1:N; }
};
template<class Driver> int Cases(int n) {
    for (int t=0;t<n;++t) {
        Trial q{t};
        Driver d(q);
        Point p{float(t%17)+.25f,-55.f,float((t*5)%17)+.5f};
        Value(t);
        d.Move(p,q.Clear(),q.Carry(),q.Kind(),q.Form());
        Value(Bits(p.y));
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace porder
