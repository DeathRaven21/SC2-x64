#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <string>
#include <vector>

namespace scoreboardorder {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"score order %d\n",line);std::abort(); }
}
struct Trial {
    U i;
    U Size() const {
        constexpr U n[]{0,1,2,3,5,8,31,32,33,34,39,40,41,42,47,65,127,143};
        return n[i%std::size(n)];
    }
    int Score(U id) const {
        switch (i/18%8) {
        case 0:return int(id);
        case 1:return -int(id);
        case 2:return 42;
        case 3:return int(id%3)-2;
        case 4:return id%7==0?INT_MIN:(id%5==3?INT_MAX:-1);
        case 5:return int((id*63)%17);
        default:
            U x=i*747796405u+id*2891336453u;
            x=((x>>((x>>28)+4))^x)*277803737u;
            return int((x>>22)^x);
        }
    }
    std::string Name() const { return (i%2?"long comparator owner ":"x")+std::to_string(i); }
    std::string Flag() const { return i%3?"team_indicator_texture.dds":""; }
    std::string Faction() const { return i%5?"faction_uef.dds":"longer_faction_illuminate.dds"; }
};

template<class Backend> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):1024;
    for (U i=0;i<n;++i) {
        Trial trial{i};
        Backend subject(trial);
        std::printf("%u %u",i,trial.Size());
        subject.CopyRecord(trial);
        for (int budget:{-1,0,1,7}) {
            auto order=subject.Order(trial,budget);
            Check(order.size()==trial.Size());
            std::printf(" |");
            for (U id:order) std::printf(" %u",id);
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace scoreboardorder
