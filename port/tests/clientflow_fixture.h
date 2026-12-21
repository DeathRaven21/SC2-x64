#pragma once
#include "client_fixture.h"

namespace clients {
inline std::string ByteString(U value) { return std::string(1,char(value)); }
inline std::string WordString(U value) { return std::string(reinterpret_cast<char*>(&value),4); }
inline std::string AckList(U count,U beat) {
    std::string data=ByteString(count);
    for (U i=0;i<count;++i) data+=ByteString(i)+WordString(beat);
    return data;
}
inline void Payload(U i,const char* bytes,U n) {
    std::printf(" payload%u/%u",i,n);
    for (U j=0;j<n;++j) std::printf(":%02x",std::uint8_t(bytes[j]));
}

template<class Driver> int Flow(U rounds) {
    for (U k=0;k<rounds;++k) {
        U n=1+k%4;
        std::printf("\n%u",k);
        Driver d(n,(k&2)==0);
        const float delays[]={50,0,49.8046875f,-1,51,5000};
        d.Delay(delays[(k/4)%6]);
        d.Ready();
        d.Step(0);
        if (n>1) {
            d.Step(5119);
            d.Step(1);
            d.Step(5120);
        }
        for (U i=1;i<n;++i) d.Send(i,0x35,{});
        d.Step(1);
        d.Speed(int(k%11)-5);
        d.Send(0,0x37,std::string(k%19,char(k)));
        d.Send(n-1,0x38,WordString(7)+WordString(k%7));
        d.Send(n-1,0x39,WordString(k%13));
        d.Send(0,0x33,WordString(2));
        d.Send(0,0x33,WordString(1));
        d.Send(0,0x34,WordString(1));
        d.Send(0,0x34,WordString(0));
        d.Send(0,0x3a,{});
        d.Send(0,0x32,ByteString(2)+ByteString(n)+WordString(11)+ByteString(0)+WordString(99));
        d.Send(0,0x32,ByteString(0));
        d.Send(0,0x36,ByteString(241)+WordString(5));
        d.Send(0,0x36,ByteString(n-1)+WordString(7));
        d.Send(0,0x36,ByteString(n-1)+WordString(2));
        d.Notify();

        // One player queues an advance spanning two simulation steps.
        // A slow second remote holds the group acknowledgement for 50 ms.
        d.Send(0,4,std::string(65+k%60,'x'));
        d.Send(0,0,WordString(2));
        if (n>1) {
            d.Send(1,7,ByteString(k));
            d.Send(1,0,WordString(1));
        }
        d.Step(0);
        d.Step(51);
        d.Step(1);
        for (U i=2;i<n;++i) {
            d.Send(i,6,Nickname(i));
            d.Send(i,0,WordString(1));
        }
        d.Step(1);
        if (n>1) d.Step(5120);
        for (U i=1;i<n;++i) {
            d.Send(i,0x32,AckList(n,1));
            d.Send(i,0x32,AckList(n,0));
        }
        d.Step(1);
        d.Dispatch(1);
        for (U i=1;i<n;++i) {
            d.Send(i,8,ByteString(7));
            d.Send(i,0,WordString(1));
            d.Send(i,0x32,AckList(n,2));
        }
        d.Step(1);
        d.Dispatch(2);
        for (U i=0;i<n;++i) {
            d.Send(i,1,ByteString(k%3==0 ? 100+i : 220));
            d.Send(i,9,"after switch");
            d.Send(i,1,ByteString(100+i));
            d.Send(i,10,"still suppressed after bad switch");
            if (k%5==0) d.Send(i,2,{});
            d.Send(i,0,WordString(1));
            if (i) d.Send(i,0x32,AckList(n,3));
        }
        d.Step(10);
        d.Dispatch(3);
        if (n>1) {
            d.Send(n-1,0x70+(k&1),{});
            d.Send(n-1,0x71,{});
        }
        d.EjectOthers();
        d.Send(0,0,WordString(1));
        d.Step(1);
        d.Dispatch(4);
        if (k%17==0) d.DumpLocal();
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace clients
