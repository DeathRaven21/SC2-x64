#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace beacon {
using U=std::uint32_t;
inline void Show(U x) { std::printf("%x,",x); }
inline U Raw(float n) { U x;std::memcpy(&x,&n,4);return x; }
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"beacon check %d\n",line);std::abort(); }
}
constexpr auto script=R"lua(
result=''
actor={OnSetTeleportDest=function(self,p)
 result=result..(self==actor and 'B' or '!')..p.x..','..p.y..','..p.z
end}
passenger={DestroyedOnTransport=function(self)
 result=result..(self==passenger and 'D' or '!')
end}
)lua";

struct Input {
    U old;
    bool terminus,found,named,stored;
    float point[3],range;
    unsigned char cost,region;
    explicit Input(U i) {
        old=(i/13)%4;terminus=(i/52)%2;found=i%3!=0;named=i%5!=0;stored=i&2;
        point[0]=6.25f;point[1]=float(i%64)-5.75f;point[2]=4.5f;
        range=30;cost=1;region=0;
        switch (i%13) {
        case 0: range=1;break;
        case 1: point[0]=-1.25f;break;
        case 2: point[2]=16;break;
        case 3: cost=254;break;
        case 4: region=255;break;
        case 5: cost=253;region=254;break;
        case 6: point[0]=-.25f;break;
        case 7: point[0]=float(i%16);point[2]=float((i/5)%16);break;
        case 8: point[0]=5;point[2]=6;range=5;break;
        case 9: range=0;point[0]=point[2]=2;break;
        case 10: cost=255;break;
        }
    }
};
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):1024;
    T session;
    for (U i=0;i<count;++i) session.Test(Input(i));
    return 0;
}
} // namespace beacon
