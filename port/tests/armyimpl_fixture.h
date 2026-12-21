#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace armyimpl {
using U=std::uint32_t;
inline U Raw(float value) { U u;std::memcpy(&u,&value,4);return u; }
inline void Show(U word) { std::printf("%x ",word); }
inline void Require(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"armyimpl failure %d\n",line);std::abort(); }
}
struct Case {
    unsigned seed,w,h;
    std::string argument;
    float minutes,radius,x,z;
    int caps[3];
    bool found,set;
    explicit Case(U i) {
        seed=i*839341u+5;
        w=2+seed%307;h=3+(seed>>4)%157;
        argument.assign((i*23)%65,char('a'+i%26));
        found=i&1;set=i&2;
        minutes=i%23==0 ? 1.e10f:float(int(i%100)-15)*.21f;
        radius=float(i)+.5f;
        x=3.f-i*.01f;z=4.f-i*.04f;
        caps[0]=int(i);caps[1]=int(2-i);caps[2]=int(i*i);
    }
};
} // namespace armyimpl
