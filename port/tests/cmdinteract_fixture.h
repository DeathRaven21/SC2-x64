#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace cmdinteract {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Show(U n) { std::printf(" %x",n); }
inline U Bits(float f) { U n;std::memcpy(&n,&f,4);return n; }
inline void Goal(const int* goal) {
    Show(0x600);
    for (int i=0;i<9;++i) Show(goal[i]);
}
inline void Change(float& x,float& y,float& z,bool army) {
    Show(0x400+army);Show(Bits(x));Show(Bits(y));Show(Bits(z));
    x+=1.5f;
    z-=.25f;
}
inline void Event(U code,const char* tag,float amount) {
    Show(code);std::printf(" %s",tag);Show(Bits(amount));
}
struct Data {
    float x,z;
    float rotation[4]{1,0,0,0},physics[4]{};
    U fp,range,reply;
    bool army,nav,dead,eligible,alternate,autoVend,kill;
    int mode;
    explicit Data(U n) {
        U seed=n*2654435761u;
        auto pick=[&](U count) { return ((seed=seed*1664525u+1013904223u)>>12)%count; };
        army=n&1;nav=n&2;alternate=n&4;autoVend=n&8;kill=n&16;
        reply=pick(8);
        dead=n%13==0;eligible=n%7!=0;
        range=pick(6);
        fp=1+pick(4)+(1+pick(4))*256+(n%5!=0 ? 0x10000 : 0);
        mode=n%17==0 ? 0 : n%23==0 ? 1 : 2;
        physics[0]=float(int(pick(25))-12)*.125f;
        physics[1]=float(int(pick(25))-12)*.125f;
        physics[2]=.25f+float(pick(20))*.25f;
        physics[3]=.25f+float(pick(20))*.25f;
        x=float(16+int(pick(193)-96)*.125f);
        z=float(16+int(pick(193)-96)*.125f);
        switch (n%9) {
        case 0:x=z=16;break;
        case 1:x=16;z=18;break;
        case 2:x=17;z=22;break;
        case 3:x=16;z=23;rotation[0]=.70710677f;rotation[2]=.70710677f;break;
        case 4:x=17;z=19;rotation[0]=0;rotation[1]=1;break;
        case 5:x=19;z=15;rotation[0]=.9238795f;rotation[2]=-.3826834f;break;
        case 6:x=25;z=27;break;
        }
    }
};
template<class Runner> int Cases(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Runner::Init();
    for (int i=0;i<n;++i) {
        Data d(i);
        Runner r(d);
        Show(i);
        r.Direct();
        for (bool vendor:{false,true}) {
            r.Create(vendor,d.mode);
            for (int state:{0,1,2,3,4,10}) r.Step(state);
            r.Destroy(i%5);
        }
        std::putchar('\n');
    }
    Runner::Finish();
    return 0;
}
} // namespace cmdinteract
