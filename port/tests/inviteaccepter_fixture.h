#pragma once
#include "gamefinder_fixture.h"

namespace inviteaccepter {
using gamefinder::U;
using gamefinder::Id;
using gamefinder::Wide;
using gamefinder::Check;
struct Trial {
    U i,round=0,tick=0,queued=0;
    bool provider=false;
    bool inGame() const { return i&1; }
    bool readable() const { return i&2; }
    bool ranked() const { return i&4; }
    bool Read() const {
        std::printf(" read%u.%u",unsigned(readable()),unsigned(ranked()));
        return readable();
    }
    U Step() {
        ++tick;
        Check(tick<9);
        const U gate=tick>5?5:(i+tick+round)%5;
        std::printf(" gate%u",gate);
        return gate;
    }
    Id Lobby() const { return Id(gsmreceive::Bits(i,round))<<32|gsmreceive::Bits(i,round+3); }
    Id Sender() const { return Id(gsmreceive::Bits(i,round+7))<<32|gsmreceive::Bits(i,round+11); }
    bool Platform() const { return !provider && (i+round)%4!=0; }
    bool UserPresent() const { return provider || Platform() || i%2!=0; }
    Id User() const {
        std::printf(" user");
        return Lobby()+13;
    }
    std::string Name(Id id) const {
        std::printf(" name%llx",Wide(id));
        return "MockPersona"+std::to_string(id);
    }
    void Record(Id lobby,Id sender,U direct,Id player,U slot,const std::string& name,bool active) {
        ++queued;
        std::printf(" queued%llx.%llx.%u.%llx.%u.%s.%u",Wide(lobby),Wide(sender),direct,
                    Wide(player),slot,name.c_str(),unsigned(active));
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%u",i);
        {
            Host host(t);
            for (;t.round<3;++t.round) {
                t.tick=0;
                bool direct=(i+t.round)%2;
                Check(host.Accept(t.Sender(),t.Lobby(),direct));
                Check(!host.Accept(91,17,!direct));
                host.Pump();
                Check(t.queued==t.round+1);
            }
            if (i%5==3) Check(host.Accept(1234,5678,true));
        }
        t=Trial{i};
        t.provider=true;
        {
            Host host(t);
            for (;t.round<4;++t.round) {
                t.tick=0;
                const U before=t.queued;
                const bool first=t.round&1,second=t.round&2;
                host.Receive(t.Sender(),t.Lobby(),first,(i+t.round)&1);
                host.Receive(91,17,second,(i+t.round+1)&1);
                const bool expected=first || second || !(t.inGame() && t.readable() && t.ranked());
                Check(host.Running()==expected);
                if (expected) host.Pump();
                Check(t.queued==before+expected);
            }
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace inviteaccepter
