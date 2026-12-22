#pragma once
#include "gsmreceive_fixture.h"

namespace asyncnetwork {
using gsmreceive::U;
using gsmreceive::Check;
struct Schedule {
    bool pending=false,inside=false,waitPump=false;
    void Launched() {
        Check(!pending);
        pending=true;
        std::printf(" start");
    }
    template<class Invoke> void Run(Invoke invoke) {
        Check(!inside && pending);
        pending=false;
        inside=true;
        invoke();
        inside=false;
    }
    void Sleep(U milliseconds) { std::printf(" sleep%u",milliseconds); }
};
struct Trial {
    U i;
    U Polls() const { return i%6; }
    U Interval() const { return 1+gsmreceive::Bits(i,17)%53; }
    U Result() const { return (i/3)%2?2:3; }
    U Flow() const { return i/5%3; }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Host host;
            host.Show();
            host.Stop();
            host.Wait();
            for (U j=0;j<3;++j) {
                Trial t{i+j*7};
                host.Begin(t);
                host.Show();
                if (t.Flow()==0) host.Stop();
                else if (t.Flow()==1) host.Pump();
                else host.Wait();
                host.Show();
                host.Stop();
                host.Wait();
                host.Show();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace asyncnetwork
