#pragma once
#include "gsmpeers_fixture.h"

namespace skirmishtransport {
using gsmpeertest::U;
using gsmpeertest::Check;
using gsmpeertest::Sent;
struct Trial {
    U i;
    U Seed() const { return i*2654435769u; }
    U Count() const { return i%4; }
    U Id() const { return (Seed()>>8)%10000+1; }
    bool LaunchResult() const { return i&16; }
    bool Label() const { return i&8; }
    const char* Player() const {
        constexpr const char* names[]{"one","?","Long synthetic player name","guest %d"};
        return names[(i/32)%4];
    }
    const char* Text() const {
        constexpr const char* texts[]{"Hi","$test%s","lobby text longer than the inline buffer",
                                     "utf8 \xc3\xa9","first\nsecond",""};
        return texts[(i/128)%6];
    }
    const char* Option() const { return i&4?"Team spawn":"Fog of war"; }
    const char* Value() const { return i&128?"random":"explored"; }
};
inline Trial trial{};
inline std::string Localize(const char* table,const char* key) {
    Check(std::string(table)=="skirmish_menu" && std::string(key)=="host_changed_settings");
    return "game change";
}
inline void Label(const char* text) { std::printf(" [%s]",text); }
inline bool Start() { std::printf(" launch%d",trial.LaunchResult());return trial.LaunchResult(); }
template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<n;++i) {
        trial={i};
        std::printf("%u",i);
        T probe;
        probe.Chat();
        if (i&1) probe.Change();
        probe.Launch();
        std::putchar('\n');
    }
    return 0;
}
} // namespace skirmishtransport
