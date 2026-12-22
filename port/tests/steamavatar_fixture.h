#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace steamavatar {
using U=unsigned;
using Id=std::uint64_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"avatar check %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    bool Active() const { return i%7!=2; }
    Id User() const { return 0xaf32761200000001ULL+(Id(i)<<29); }
    int Handle() const { return i%5?int(i+20):-1; }
};
inline Trial t{};
inline U step=0;
inline int Avatar(Id id,int kind) {
    Check(step++==0 && id==t.User() && kind==1);
    return t.Handle();
}
inline bool Size(int handle,U& w,U& h) {
    Check(step++==1 && handle==t.Handle() && w==3 && h==5);
    if (t.i%8!=3) {
        w=t.i%29;
        h=t.i%13;
    }
    return t.i%8<3;
}
inline bool Fill(int handle,char* out,int bytes) {
    Check(step++==2 && handle==t.Handle() && bytes>=0 && (!bytes || out));
    for (int k=0;k<bytes;++k) {
        Check(!out[k]);
        out[k]=char(t.i+k*31);
    }
    return t.i%3!=1;
}
inline void Result(bool ok,U width,U height,const char* data,U size) {
    Check(step==(t.Active()?3u:0u));
    Check(t.Active()?size==width*height*4:size==3);
    U digest=0;
    for (U i=0;i<size;++i) digest=digest*37+static_cast<unsigned char>(data[i]);
    std::printf(" %u.%u.%u.%u.%u.%08x",ok,width,height,size,data!=nullptr,digest);
}
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        t={i};
        step=0;
        Driver d;
        std::printf("%u",i);
        d.Load();
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamavatar
