#pragma once
#include "gsmreceive_fixture.h"

namespace lanprovider {
using gsmreceive::U;
using gsmreceive::Check;
using gsmreceive::Bits;
struct Trial {
    U i;
    U Id() const { return Bits(i,94); }
    U Address() const { return Bits(i,31); }
    unsigned short Port() const { return static_cast<unsigned short>(Bits(i,74)); }
    unsigned short GamePort() const { return static_cast<unsigned short>(Bits(i,22)); }
    U Type() const { return i%5==0?Bits(i,39):i%4; }
    bool Success() const { return i%7!=4; }
    bool Game() const { return i%9!=5; }
    U Rounds() const { return 1+i%3; }
};
inline void Log(const char* text) { std::printf(" [%s]",text); }
inline void Send(const char* begin,U count,U address,unsigned short port) {
    std::printf(" ->%x:%u",address,unsigned(port));
    gsmreceive::Sent(begin,count);
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Trial t{i};
            Host host(t);
            host.Show();
            host.Address();
            host.Find(false);
            host.Inject(0xf5);
            if (i%4!=1) {
                host.Find(true);
                host.Find(true);
                host.Pump(true);
                host.Show();
                host.Inject(0xf5);
                if (i%4==2) {
                    host.Stop();
                    host.Stop();
                    host.Show();
                }
            }
            if (i%4!=3) {
                host.Begin();
                host.Begin();
                host.Pump(false);
                host.Show();
                host.Inject(0xf6);
                host.Inject(0x45);
            }
            if (i%11!=0) {
                host.Close();
                host.Show();
                host.Close();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace lanprovider
