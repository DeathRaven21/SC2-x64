#pragma once
#include "customaidefs_fixture.h"
#include <map>
namespace customaiload {
using namespace customaiowners;
using Values=std::map<std::string,std::string>;

struct Case : customaidefs::Case {
    int Slot() const { return int((i*17)%12)-1; }
    unsigned Count() const { return (i*7)%19; }
    unsigned char Key(U j) const { return static_cast<unsigned char>((i*13+j*7)%11); }
    unsigned char PlayerSlot(U j) const { return static_cast<unsigned char>((i*23+j*5)%8); }
    bool FromPlayer() const { return i%3!=0; }
    bool Settings() const { return i%3==1; }
    std::string Difficulty(U n) const {
        constexpr const char* names[]{"Easy","Normal","Hard","Cheat","Custom","easy","","X"};
        return names[(i/3+n)%8];
    }
    Values Config() const {
        constexpr const char* profiles[]{"a","b","c","d","custom"};
        constexpr const char* plans[]{"k1","k2","k3"};
        constexpr const char* ranges[]{"-0.5","0","0.11111","1.5"," -0.01!","2.50","-3.25","text",
                                        "1.500000001","-0.500000001","+11.2e-2","0.08375"};
        Values settings{{"aitype",profiles[(i/3)%5]},{"plan",plans[(i/5)%3]},
                        {"next","discarded"},{"amount","17.25"}};
        if (i%7) settings.emplace("scale",ranges[(i/5)%12]);
        return settings;
    }
};
inline void Player(bool found,U id,U slot,const std::string& difficulty,U values) {
    std::printf(" found%u#%u.%u/%u",U(found),id,slot,values);Text(difficulty);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    Probe p;
    for (U i=0;i<count;++i) {
        std::printf("%u",i);
        Case t{{{{i}}}};
        p.Lookup(t);
        p.Load(t);
        p.Dump();
        p.Clear();
        std::puts("");
    }
    return 0;
}
} // namespace customaiload