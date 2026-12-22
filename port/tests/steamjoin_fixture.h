#pragma once
#include "steamowner_fixture.h"

namespace steamjoin {
using namespace steamowner;
struct Case : Trial {
    Id Lobby() const { return Key(22+round); }
    Id Ticket() const { return index%13==1?0:Key(127+round); }
    Id Expected() const { return Key(51+round); }
    Id Join(Id id) const {
        std::printf(" request%llx",Wide(id));
        return Ticket();
    }
    Id Owner(Id id) const {
        std::printf(" owner%llx",Wide(id));
        switch ((index+round)%4) {
            case 0:return Expected();
            case 1:return Expected()^(Id(7)<<55);
            case 2:return Expected()^1;
            default:return index%7==2?Id(1)<<55:Key(1);
        }
    }
    static void Connect(Id id) { std::printf(" connect%llx",Wide(id)); }
    static void Fail() { std::printf(" failed"); }
};
inline void State(U state,U kind,U progress,Id id,Id expected,U allow,Id entered,Id data) {
    std::printf(" [%u.%u.%u.%llx.%llx.%u.%llx.%llx]",state,kind,progress,Wide(id),Wide(expected),
                allow,Wide(entered),Wide(data));
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Case c{{i}};
        std::printf("%u",i);
        {
            Host host(c);
            for (;c.round<3;++c.round) {
                U step=i+19*c.round;
                Check(host.Join(step&1,(step%7==2)?0xf4u:0,c.Expected(),c.Lobby()));
                Check(!host.Join(false,0,0,0));
                host.Show();
                U args[6]{U(c.Lobby()),U(c.Lobby()>>32),0,0,step%9==3?2u:1u,0};
                host.Result(args,false,c.Ticket()+1);
                host.Result(args,step%11==8,c.Ticket());
                if (step%13==4) host.Close();
                host.Flush();
                host.Show();
                if (step&2) Check(host.Leave());
                else host.Close();
                host.Show();
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamjoin
