#pragma once
#include "aniresource_fixture.h"
#include "float_fixture.h"

namespace cmdsync {
using anires::Check;
using anires::U;
inline void Show(U n) { std::printf(" %x",n); }
inline U Packed(U n) { return n%11?0x1e3779b9u*n:~0u; }
struct Data {
    U n,tick,previous,states[3],flags;
    float p[3];
    explicit Data(U i):n(i),tick(i%17==0?0:(i%17==1?0xffffffffu:23+i)),
        previous(i%7==0?tick:i%7==1?tick+1:tick-1),states{(i>>1)%4,(i/7)%4,(i/11)%4},
        flags(i>>2&255u),p{float(i*3)+.875f,1,float(-int(i*19))-.875f} {
        if (i%31==0) p[0]=floats::FromBits(0x7fc12345u);
        if (i%31==1) p[2]=0x1p35f;
        if (i%31==2) p[0]=p[2]=-1;
        if (i%31==3) p[0]=32768;
    }
    bool Parent() const { return n&1; }
    U InitialState() const { return n%29==0?3:n%13==1?1:0; }
    U First() const { return n%19==1?0:1; }
    U Mask() const { return n%7==2?0:7; }
};
template<class Driver> int Cases(int argc,char** argv,const char* path) {
    Driver::Init();
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Data data(i);
        Driver trial(data);
        trial.Run();
        FILE* f=std::fopen(path,"w+b");Check(f);
        trial.Save(f);
        std::rewind(f);
        for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
        std::rewind(f);
        trial.Load(f);
        Check(std::fgetc(f)==EOF);
        std::fclose(f);
        std::puts("");
    }
    Check(!std::remove(path));
    Driver::Finish();
    return 0;
}
} // namespace cmdsync
