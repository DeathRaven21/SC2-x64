#pragma once
#include "gsmplayer_fixture.h"
#include <vector>

namespace gsmcallbacks {
using gsmplayer::U;
using gsmplayer::Check;
using gsmplayer::Bits;

struct Trial {
    U i;
    bool Attached() const { return i%3!=1; }
    bool Child() const { return i%3==2; }
    bool Accept() const { return bool(i&1); }
    bool ActiveConnector() const { return (i/2)%3==0; }
    bool External() const { return i%5==4; }
    U Id() const { return Bits(i,5); }
    U Tick() const { return Bits(i,7); }
    std::string Bytes() const { return gsmplayer::Name(i,1); }
    std::vector<std::string> Names() const {
        std::vector<std::string> names;
        for (U n=0;n<i%8;++n)
            names.emplace_back((n*7+i)%31,char('a'+(n+i)%26));
        return names;
    }
};
inline void Requests(bool expired,bool accept) { std::printf(" ready%u.%u",expired,accept); }
inline void Host(bool success,U reason) { std::printf(" host%u.%x",success,reason); }
inline void Event(U id) { std::printf(" event%u",id); }
inline void Payload(U id,const char* data,U count) {
    std::printf(" data%x.",id);
    for (U n=0;n<count;++n) std::printf("%02x",static_cast<unsigned char>(data[n]));
}
inline void Names(U tick,const std::vector<std::string>& names) {
    std::printf(" tick%x",tick);
    for (const auto& s:names) std::printf(".%s",s.c_str());
}
inline void Logged(const char* text) {
    if (std::strstr(text,"GameSessionManager::Disconnect")) std::printf(" [%s]",text);
}
template<class Driver> int Run(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        std::printf("%u",i);
        {
            Driver host;
            Trial t{i};
            host.Menu(t);
            host.World(t);
        }
        std::puts("");
    }
    return 0;
}
} // namespace gsmcallbacks
