#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "float_fixture.h"

namespace gameapp {
using U=std::uint32_t;
inline void Check(bool v) { if (!v) std::abort(); }
inline unsigned clocks,contexts;
inline std::int64_t Ticks() { ++clocks;return INT64_C(0x43210fff12340000)+clocks; }
inline void Names(const std::string& a,const std::string& b,bool log,bool fallback,bool blocked) {
    std::printf(" %s/%s=%d%d%d",a.c_str(),b.c_str(),int(log),int(fallback),int(blocked));
}
inline void State(U saver,bool launch,bool minimized,bool main,bool secondary,bool first,
                  std::int64_t ticks,bool tracker,const unsigned char* product) {
    std::printf(" %u.%d%d%d%d%d.%lld.%u.%d ",saver,int(launch),int(minimized),int(main),
                int(secondary),int(first),static_cast<long long>(ticks),clocks,int(tracker));
    for (unsigned i=0;i<16;++i) std::printf("%02x",product[i]);
}
inline void Directories(const std::string& a,const std::string& b,const std::string& c) {
    std::printf(" %s:%s:%s",a.c_str(),b.c_str(),c.c_str());
}
inline void Keys(bool restricted) { std::printf(" %d.%u",int(restricted),contexts); }
inline void Sample(unsigned n,U median) { std::printf(" %u.%x",n,median); }
template<class T>
int Run(int argc,char** argv) {
    T target;
    floats::Random values{0x38aadb2};
    const unsigned count=argc>1?unsigned(std::atoi(argv[1])):4096;
    for (unsigned i=0;i<count;++i) {
        std::printf("%u",i);
        std::string a(i%33,'a'+i%25),b((i*7)%49,'A'+i%25);
        target.Base(a,b,i&1);
        target.Begin();
        for (U j=0;j<2;++j) {
            U flag=i^(j?15u:0u);
            target.Activate(flag&1,flag&2,flag&4,flag&8);
        }
        for (unsigned j=0;j<(i%27)+1;++j) {
            float seconds=i%3?values.Value():float(values.Next()%3)*.001f;
            target.Push(seconds);
        }
        target.End(i);
        std::puts("");
    }
    return 0;
}
} // namespace gameapp
