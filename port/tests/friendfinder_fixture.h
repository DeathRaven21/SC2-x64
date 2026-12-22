#pragma once
#include "gamefinder_fixture.h"

namespace friendfinder {
using gamefinder::U;
using gamefinder::Id;
using gamefinder::Wide;
using gamefinder::Check;
struct Trial : gamefinder::Trial {
    U tick=0;
    std::array<bool,16> requested{};
    explicit Trial(U trial):gamefinder::Trial{trial} {}
    U Count(U flags) const {
        Check(flags==4);
        std::printf(" count%u",i%13);
        return i%13;
    }
    void Step() {
        Check(++tick<50);
        std::printf(" step");
    }
    Id Peer(U index,U flags) const {
        Check(flags==4 && index<i%13);
        std::printf(" peer%u",index);
        return 0x110000100100000ULL+index;
    }
    Id Lobby(U index) const {
        if ((index+i)%7==4) return 0;
        return 0x180000000000000ULL | (Id(i)<<16) | (index%5);
    }
    bool Played(Id id,Id& game,Id& lobby) const {
        std::printf(" played%llx",Wide(id));
        game=0x3180000000042ULL+i;
        if (id==user()) {
            lobby=0;
            return i%11!=0;
        }
        U index=U(id-0x110000100100000ULL);
        Check(index<i%13);
        lobby=Lobby(index);
        if ((index+i)%9==5) game^=Id(1)<<32;
        return (index+i)%9!=1;
    }
    std::string Name(Id id) const {
        std::printf(" persona%llx",Wide(id));
        return "SyntheticFriend"+std::to_string(id);
    }
    std::string Get(Id lobby,const char* key) const {
        if (std::strcmp(key,"name")==0) {
            std::printf(" name");
            if ((i+U(lobby))%3==0 && !requested[lobby%16]) return {};
            return "NotThePersona";
        }
        return data(lobby,key);
    }
    void Request(Id lobby) {
        Check(!requested[lobby%16]);
        requested[lobby%16]=true;
        gamefinder::RequestData(lobby);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        Trial t{i};
        {
            Host host(t);
            host.Clear();
            if (!t.lateListener()) host.Listen();
            host.Search();
            if (i%11==1) host.Search();
            if (i%23==4) {
                host.Clear();
                host.Search();
            }
            host.Pump();
            host.Show();
            host.Listen();
            for (U j=0;j<=i%13;++j) host.Lookup(t.Lobby(j));
            host.Clear();
            host.Show();
            if (i%19==5) host.Search();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace friendfinder
