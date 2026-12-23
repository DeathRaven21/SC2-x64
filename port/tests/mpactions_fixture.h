#pragma once
#include "mpsummary_fixture.h"

namespace mpactions {
using namespace mpsummary;
inline U i;
inline bool Open() { return i%7!=0; }
inline bool HasWorld() { return i%9!=0; }
inline bool Paused() { return i%3==1; }
inline bool Mark(int j) { return (i>>(2+j))&1; }
inline bool Toggle(int j) { return (i>>(6+j))&1; }
inline bool Present(int j) { return (i>>(5+j))&1; }
inline int Rows() { return int(i%4)+1; }
inline U Slot(int j) { return U(j*3+41); }
inline U CountFor(int category) { return (i*37+U(category)*11)%6; }
inline std::uint64_t Id(U slot) { return 0xaf32000000000000ULL+slot*157+i*1009; }
inline bool Remote(U slot) { return (i+slot)%3!=2; }
inline bool Found(U slot) { return (i+slot)%5!=0; }
inline void Activate(bool show) { Check(!show);std::printf(" leave"); }
inline void Request(int reason,bool immediate) { Check(reason==7 && !immediate);std::printf(" exit"); }
inline void Replay(int mode,bool show) { Check(!mode && show);std::printf(" save"); }
inline void Pause() { std::printf(" pause"); }
inline void Chat() { std::printf(" chat"); }
inline void Draw(int category) { std::printf(" draw%d",category); }
inline void Page() { std::printf(" stat"); }
inline void Read() { std::printf(" game"); }
inline void Show(std::uint64_t user) { std::printf(" profile%llx",static_cast<unsigned long long>(user)); }
inline void Status(U tab,int category,int count,int pos,U current,bool navigation,U bits,int radio) {
    std::printf(" %u.%d.%d.%d.%u.%d.%x.%d",tab,category,count,pos,current,navigation,bits,radio);
}
struct Input {
    U action,type,key=0,button=0,axis=1;
    int x=0,y=0,sampleX=0,sampleY=0,source=0;
};
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (i=0;i<n;++i) {
        std::printf("%u",i);
        Probe p;
        auto send=[&](Input e) { p.Send(e); };
        auto stick=[&](int x,int y,int sx,int sy) { send({5,12,0,0,1,x,y,sx,sy}); };
        auto press=[&](U b) { send({6,16,0,b,0,0,0,0,b==8?32767:-32768}); };
        send({3,0,0,0,0,0,0,0,0,int(i%4)});
        send({4,7,0});
        send({4,10,13});
        send({4,10,12});
        send({1,7,1});
        send({2,7,1});
        if (HasWorld()) {
            send({7,7,1,0,0,0,0,0,0,int(i%Rows())});
            send({7,7,1,0,0,0,0,0,0,7+int(i%Rows())});
            send({7,7,1,0,0,0,0,0,0,7+Rows()});
            send({7,7,0});
        }
        p.Dump();
        for (int k=0;k<5;++k) press(7);
        for (int k=0;k<4;++k) press(11);
        p.Dump();
        press(10);
        press(8);
        press(9);
        press(6);
        p.Dump();
        stick(7849,0,0,0);
        stick(-7850,7849,0,0);
        stick(7850,-7848,0,0);
        stick(0,-32768,0,-32768);
        stick(-32768,7848,0,0);
        stick(-7849,32767,0,32767);
        stick(0,32767,0,32767);
        p.Dump();
        send({5,12,0,0,2,10000,0});
        send({5,11,0,0,1,10000,0});
        send({6,13,0,7});
        for (U b:{2u,4u,5u,6u,6u,6u,6u,3u}) press(b);
        send({0,0});
        p.Dump();
        std::puts("");
    }
    return 0;
}
} // namespace mpactions
