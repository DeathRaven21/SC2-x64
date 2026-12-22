#pragma once
#include "scgameowner_fixture.h"

namespace scgameremoval {
using namespace scgameowner;
using Byte=unsigned char;
inline const char* script=R"lua(
function LOC(msg)
    assert(msg=="<LOC Engine0002>%s disconnected.")
    return "Disconnected [%s]"
end
)lua";
struct Trial {
    U i;
    bool Match() const { return i&1; }
    bool Human() const { return i&2; }
    bool Observer() const { return i&4; }
    bool Summary() const { return i&8; }
    bool Final() const { return i%7!=1; }
    bool Countdown() const { return i%9!=1; }
    bool Multi() const { return i%11!=4; }
    bool PhaseOne() const { return i%3!=1; }
    bool Active() const { return i%5!=0; }
    bool Notice() const { return i%13!=4; }
    bool Missing() const { return !Summary() && i%13==6; }
    bool Pending() const { return i%7!=2; }
    U Target() const { return i%23==0?31:32; }
    U Leaving() const { return i%17==8?31:32; }
    U Id(U slot) const { return 31+slot; }
    const char* Name(U slot) const {
        if (!slot) return "Commander";
        constexpr const char* names[]{"","P","One very long name here",u8"Étoile",u8"小明"};
        return names[i/2%5];
    }
    U Reason() const { return (i<<5)|3; }
};
inline U trial;
inline std::string Lookup(const char* table,const char* key) {
    if (!table) {
        Check(!std::strcmp(key,"dialog_ok"));
        return "Fine";
    }
    Check(!std::strcmp(table,"host_game") && !std::strcmp(key,"player_disconnected"));
    static constexpr const char* messages[]{
        "prefix: disconnected",u8"1234567 déconnecté","1234567",u8"一二三四五六七 left","1234567 left."};
    return messages[trial%5];
}
inline void Prompt(const char* text,const char* label,bool waiting,bool pause) {
    Show(text,waiting,pause);
    std::printf("(%s)",label);
}
inline void Lost(const std::string& msg) { std::printf(" lost[%s]",msg.c_str()); }
inline void Line(const std::string& msg) { std::printf(" line[%s]",msg.c_str()); }
inline void Packet(U type) { std::printf(" send%u",type); }
inline void Removed(U id,U reason) { std::printf(" remove%u/%u",id,reason); }
inline void Flags(bool launching,float countdown,bool final,bool lost,U id,U players,U humans) {
    State(launching,countdown);
    std::printf(" %u%u.%u.%u.%u",U(final),U(lost),id,players,humans);
}
inline void Result(bool success,U reason) { std::printf(" =%u.%u",U(success),reason); }
template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Test test;
    for (U i=0;i<n;++i) {
        visible=false;
        trial=i;
        std::printf("%u",i);
        test.Step(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgameremoval
