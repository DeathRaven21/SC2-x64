#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace mpavatar {
using U=std::uint32_t;
using Id=std::uint64_t;
inline U i;
inline void Verify(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"mp avatar %u:%d\n",i,line);std::abort(); }
}
inline bool Active() { return i%11!=0; }
inline bool Provided() { return i%17!=8; }
inline bool Custom() { return i&1; }
inline bool Visible() { return i&2; }
inline U Faction() {
    U values[]{0,1,2,3,4,254,255};
    return values[(i/2)%7];
}
inline Id User() { return 0x9876514300000001ULL+(Id(i)<<22); }
inline std::vector<unsigned char> target;
inline int Avatar(Id user,int kind) {
    Verify(user==User() && kind==1);
    std::printf(" avatar");
    return int(i)-31;
}
inline bool Size(int index,U& w,U& h) {
    Verify(index==int(i)-31);
    w=i%21+1;h=i%12+1;
    return i%4>1;
}
inline bool Fill(int index,char* out,int bytes) {
    Verify(index==int(i)-31 && bytes==int((i%21+1)*(i%12+1)*4));
    for (int k=0;k<bytes;++k) out[k]=char(i+k*61);
    return i%3!=0;
}
inline void Create(U w,U h,U format) {
    Verify(format==2 && w==i%21+1 && h==i%12+1);
    target.resize(w*h*4);
    std::printf(" create[%ux%u]",w,h);
}
inline bool Lock(U& pitch,void*& out) {
    pitch=(i%21+1)*4;
    out=target.data();
    return true;
}
inline bool Unlock() { std::printf(" unlock");return true; }
inline void Result(bool visible,const char* path) {
    U value=0;
    for (auto c:target) value=value*37+c;
    std::printf(" %d[%s]%08x\n",visible,path,value);
}
template<class Probe> int Run(int argc,char** argv) {
    U total=argc>1?U(std::atoi(argv[1])):512;
    for (i=0;i<total;++i) {
        target.clear();
        std::printf("%u",i);
        Probe().Apply();
    }
    return 0;
}
} // namespace mpavatar
