#pragma once
#include "float_fixture.h"
#include <string>
#include <vector>

namespace customaioptions {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"custom AI options at %d\n",line);std::abort(); }
}
inline std::string Item(U i) {
    switch (i%9) {
    case 0:return {};
    case 1:return "one";
    case 2:return "One";
    case 3:return "option with a long label";
    case 4:return std::string("AI\0hidden",9);
    case 5:return std::string("AI\0second",9);
    case 6:return std::string(15,'a');
    case 7:return std::string(16,'a');
    default:return "AI";
    }
}
inline void Text(const std::string& value) {
    std::printf(" %u:",U(value.size()));
    for (auto c:value) std::printf("%02x",static_cast<unsigned char>(c));
}
inline void Entry(U key,U bits) { std::printf(" %08x=%08x",key,bits); }

template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random random{0xc31dd0};
    constexpr U values[]={0,0x80000000u,0x7f800000u,0xff800000u,0x7fc12345u,0x7fa12345u,
                          0x3f800000u,0xbf800000u,0x3f800001u,0x3f7fffffu,1,0x80000001u};
    for (U i=0;i<count;++i) {
        Probe p;
        std::printf("%u",i);
        p.Bounds();
        U lo=values[(i/12)%12],hi=values[i%12];
        if (i%3==2) { lo=random.Next();hi=random.Next(); }
        p.SetBounds(lo,hi);
        for (U n:{lo,hi,values[(i/2)%12],random.Next()}) {
            p.Set(n);
            p.Bounds();
        }
        U size=i%17;
        for (U j=0;j<size;++j) {
            p.AddName(Item(random.Next()));
            if (j%3 || i%2) p.AddValue(Item(random.Next()));
        }
        p.Selected();
        for (U j=0;j<5;++j) {
            std::string s=Item(random.Next());
            p.Select(s);
            p.Selected();
            std::printf(" %d",p.Find(s));
        }
        U keys=i%27;
        for (U j=0;j<keys;++j) {
            U key=j%4?random.Next()%12-3:random.Next();
            U value=j==1?0x7fa54321u:random.Next();
            if (j%3==0) p.SetDefault(key,value);
            else p.Insert(key,value,random.Next());
            p.GetDefault(key);
        }
        p.GetDefault(random.Next());
        p.Copy(i%3);
        p.Dump();
        if (keys) {
            p.Erase(random.Next(),random.Next());
            p.Dump();
        }
        std::puts("");
    }
    return 0;
}
} // namespace customaioptions