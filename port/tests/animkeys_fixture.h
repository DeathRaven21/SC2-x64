#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"
#include <algorithm>
#include <cstring>

namespace animkeys {
using anires::Check;
using anires::U;

inline std::string Key(U i) {
    if (!i) return {};
    if (i==1) return "stand";
    if (i==2) return "STAND";
    if (i==3) return "standby";
    if (i==4) return " ";
    if (i==5) return std::string("stand\0ignored",13);
    if (i==6) return std::string("\0noname",7);
    if (i%7==0) return "action_with_a_long_animation_name_"+std::to_string(i);
    std::string name="run_";
    name+=char(33+i%190);
    return name+std::to_string(i);
}
inline void Name(const char* text) {
    std::printf("%u/",unsigned(std::strlen(text)));
    for (auto* s=reinterpret_cast<const unsigned char*>(text);*s;++s) std::printf("%02x",*s);
}
inline void Bytes(const char* data,U size) {
    if (!data) std::printf("-");
    else {
        for (U i=0;i<size;++i) std::printf("%02x",unsigned(static_cast<unsigned char>(data[i])));
        Check(data[size]==0);
    }
    std::printf(" ");
}

template<class Driver> int Cases(int argc,char** argv) {
    Driver::Init();
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Driver d;
        floats::Random rnd{i+0x71cf60};
        auto bytes=Key(i%37);
        U limit=i%3?U(bytes.size()):U(bytes.size()/2);
        d.Strings(bytes,limit);
        U count=i%57;
        for (U j=0;j<count;++j) {
            U index=i%4==0?j:i%4==1?count-j-1:rnd.Next()%62;
            auto name=Key(index);
            U mode=(i+j)%5;
            d.Add(name,mode,rnd.Next()%9);
        }
        d.Trace();
        for (U j=0;j<4;++j) {
            U begin=rnd.Next()%(d.Size()+1),end=rnd.Next()%(d.Size()+1);
            if (begin>end) std::swap(begin,end);
            if (i%12==j) { begin=0;end=d.Size(); }
            d.Erase(begin,end);
            d.Add(Key((i+j)%9),j,i%9);
        }
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace animkeys
