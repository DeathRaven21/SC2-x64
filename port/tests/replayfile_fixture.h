#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace replayfile {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Case {
    std::string name,mods,scenario;
    std::vector<std::string> names,teams;
    std::vector<U> players;
    std::vector<std::vector<U>> controls;
    bool cheats;
    U seed;
    explicit Case(unsigned i) {
        U state=i+711u;
        auto draw=[&]() { return state=1664525u*state+1013904223u; };
        auto bytes=[&](U n) {
            std::string value(n,'\0');
            for (auto& c:value) c=char(draw()>>24);
            if (n) value[n/2]=0;
            return value;
        };
        name=i%4==1?"Skirmish":std::string(i%37,'n');
        mods=bytes(i%11);
        scenario=bytes((draw()>>16)%130);
        unsigned count=i%8;
        if (i%128==65) count=65;
        if (i%512==255) count=255;
        for (U j=0;j<count;++j) {
            names.push_back(std::string((i+j)%21,'p')+std::to_string(j));
            players.push_back(draw());
        }
        cheats=i&1;
        for (U j=0;j<(i/2)%9;++j) {
            teams.push_back(bytes((draw()>>16)%53));
            auto& ids=controls.emplace_back();
            for (U id=0;id<count;++id) if (draw()>>31) ids.push_back(id);
        }
        seed=draw();
    }
};
inline void Show(unsigned i,const char* data,unsigned n) {
    std::printf("%u %u ",i,n);
    for (unsigned k=0;k<n;++k) std::printf("%02x",unsigned(std::uint8_t(data[k])));
    std::puts("");
}
} // namespace replayfile
