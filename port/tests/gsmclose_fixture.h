#pragma once
#include <cstdio>
#include <cstdlib>

namespace gsmclose {
using U=unsigned;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"gsmclose check %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    bool Attached() const { return i%7!=2; }
    U Connector() const { return i/6%3; }       // empty, expired or live
    U Waits() const { return i/18%5; }
    bool Steam() const { return i/3%2; }
    bool Lan() const { return i/11%2; }
    bool Pending() const { return i/5%2; }
    bool Mapped() const { return i/17%2; }
    U Phase() const { return i%14; }
    U Reason() const { return (i/5)%8; }
};
inline void Closed(U which,bool queued,U phase,bool manager) {
    std::printf(" p%u.%u.%u.%u",which,queued,phase,manager);
}
inline void State(U phase,bool queued,bool attached,U mapped,U pending,bool timer,bool id,
                  bool live,U state,U session,bool exiting,U done) {
    std::printf(" =%u.%u.%u.%u.%u.%u.%u.%u.%u.%u.%u.%u",phase,queued,attached,mapped,
                pending,timer,id,live,state,session,exiting,done);
}
inline void Notice(int reason) { std::printf(" exit%d",reason); }
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<count;++i) {
        Trial t{i};
        std::printf("%u",i);
        {
            Driver d(t);
            d.Show();
            switch (i%6) {
            case 0:d.Close(true);break;
            case 1:d.Close(false);break;
            case 2:d.Close(false);d.Show();d.Close(false);break;
            case 3:d.Detach();break;
            case 4:d.Exit(t.Reason(),true);break;
            default:d.Exit(t.Reason(),false);d.Show();d.Apply();break;
            }
            d.Show();
            d.Reset();
            d.Show();
            d.Drain();
            d.Show();
            d.Close(true);
            d.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace gsmclose
