#pragma once
#include "clientflow_fixture.h"
#include <cmath>
#include <limits>

namespace clients {
inline void Hist(U direction,std::uint64_t when,U length) {
    std::printf(" %u/%llu:%u",direction,static_cast<unsigned long long>(when),length);
}
template<class Driver> int Network(U rounds) {
    for (U i=0;i<rounds;++i) {
        Driver d;
        std::printf("\n%u",i);
        d.Install();
        d.Trace();
        ticks+=32;
        d.Out(1,7,WordString(123));
        d.Out(2,49,Nickname(i));
        d.In(1,0x35,{});
        d.In(2,0x35,{});
        d.In(1,0x39,WordString(i%8-4));
        d.In(1,0,WordString(1));
        d.In(1,0x32,AckList(3,1));
        d.In(2,0,WordString(1));
        d.In(2,0x32,AckList(3,1));
        d.In(1,60,{});
        d.In(2,109,{});
        d.In(1,120,{});
        d.In(2,119,{});
        ticks+=32;
        d.Test();
        d.Trace();
        d.Age(1,std::nextafter(5000.f,4000.f));
        d.Test();
        d.Age(1,5000.f);
        d.Test();
        d.Age(1,std::nextafter(5000.f,6000.f));
        d.Test();
        d.Age(1,std::nextafter(10000.f,9000.f));
        d.Test();
        d.Age(1,10000.f);
        d.Test();
        d.Age(1,1.f);
        if (i%2) d.AddRequests(i%3);
        d.Test();
        d.Trace();
        if (i%7==0) d.Dump();
        ticks+=64;
        if (i%3==0) d.In(1,0x70,{});
        else d.Age(1,std::nextafter(10000.f,11000.f));
        d.Test();
        d.Trace();
        d.Out(1,0x35,{});
        d.Out(2,15,std::string(i%101,'a'));
        d.Test();
        d.Age(2,i%4==1 ? std::numeric_limits<float>::quiet_NaN() : float(10000+i%4));
        d.Test();
        d.Trace();
        d.History();
        std::puts("");
    }
    return 0;
}
} // namespace clients
