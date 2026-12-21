#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace clients {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Packet(const char* data,unsigned n) {
    Check(n>=3 && n<=65535 && n==(std::uint8_t(data[1])|(unsigned(std::uint8_t(data[2]))<<8)));
    std::printf(" tx");
    for (U i=0;i<n;++i) std::printf("%02x",std::uint8_t(data[i]));
}
inline void Log(std::string s) {
    auto pos=s.find(" 0x");
    if (pos!=s.npos) s.resize(pos);
    // The original diagnostic omits the variadic index argument here.
    if (s.find("mEjectRequests[")!=s.npos) s="requests";
    std::printf("\n%s",s.c_str());
}
inline std::string Nickname(U i) {
    auto name=i%2 ? "a long client nickname with spaces " : "p";
    return std::string(name)+std::to_string(i);
}
struct State {
    U queued,dispatched,available,remote;
    bool ready,pending,ejected;
    int limit;
};
struct Generator {
    U x;
    U Next() { x^=x<<13; x^=x>>17; x^=x<<5; return x; }
};
inline U Base(U k) {
    const U b[]={0,1,2,127,0x7ffffffe,0x7fffffff,0x80000000,0xfffffffe,0xffffffff};
    return b[k%9];
}
template<class Driver> int Run(U rounds) {
    Generator rng{0x93651a32};
    for (U k=0;k<rounds;++k) {
        U n=k%83==82 ? 73 : k%8+1;
        Driver d(n,int(k%29)-13,(k&1)!=0);
        U b=Base(k);
        std::printf("\n%u %08x %u",k,b,d.Bits(rng.Next()));
        for (U j=0;j<n;++j) {
            U i=n-j-1;
            d.Add(Nickname(i),i,100+i%5,(i*37+31)%218);
        }
        d.Initial(n);
        d.Wait(0);
        d.Ready();
        d.Wait(1);
        for (U i=0;i<n;++i) {
            U flags=rng.Next();
            State state{b+unsigned(flags%7)-3,rng.Next(),rng.Next(),rng.Next(),
                        bool(flags&2),flags%7==2,flags%13==4,int(rng.Next()%23)-11};
            d.Set(i,state);
            for (U j=0;j<n;++j) d.Ack(i,j,b+rng.Next()%7-3);
        }
        for (U i=0;i<n;++i) {
            d.Request(0,i,b+3);
            d.Request(0,i,b-1);
            d.Request(0,i,b+2);
            d.Request(i,0,b+1);
        }
        d.Clients(n,k%23==0);
        d.Remove(0,n-1);
        d.Trace(0);
        for (auto test:{b-1,b,b+1,b+2,b+0x80000000u}) d.Gates(test);
        for (U i=0;i<5;++i) {
            d.Progress(i!=0,i==1?b-1:b,b,i==3?b+1:b,i==4?b:b+2);
            d.Wait(k+i);
        }
        d.Messages(k);
        d.Eject(0);
        d.Trace(0);
        d.Eject(0);
        d.Gates(b);
        d.Stats();
        std::puts("");
    }
    return 0;
}
} // namespace clients
