#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace hudlua {
using U=std::uint32_t;
inline void Check(bool b) { if (!b) std::abort(); }
inline void Step(char tag,U value=0) { std::printf("%c%u ",tag,value); }
constexpr const char* users[]={"alpha","bravo","charlie","expired"};
constexpr const char init[]="alpha={} bravo={} charlie={} expired={}";
struct Trial {
    U n;
    bool Pad() const { return n&1; }
    bool Open() const { return n&2; }
    bool Active() const { return !(n&4); }
    bool Saved() const { return n&8; }
    std::string Script() const {
        const char* values[]={"false","true","nil","0","1","''","'false'","{}"};
        const char* lists[]={"{}","{alpha}","{bravo,bravo}","{bravo,alpha,charlie,bravo}",
                             "{charlie,alpha}","{charlie,charlie}","{alpha,bravo}","{bravo,charlie,alpha}"};
        return std::string("assert(UIGameIsLoadingSave()==")+(Saved()?"true":"false")+") "
            "assert(UITempResearchInit(11)==11 and UITempResearchShutdown(12)==12) "
            "assert(UIGameInit(13)==13 and UIGamePostInit(14)==14) "
            "assert(UIGameIsLoadingSave()==false) "
            "local list="+lists[n/16%8]+" "
            "assert(UIGameSelectionChanged(list,'end')=='end') "
            "assert(UISetNISActive("+values[n/128%8]+",15)==15) "
            "assert(select('#',UISetLockInput("+values[(n*37/13)%8]+"))==0) "
            "assert(select('#',UIShowToolTips("+values[(n*17/5)%8]+"))==0) "
            "assert(UIGameActiveRecall(16)==16) "
            "assert(UIGameShutdown(17)==17)";
    }
};
inline void State(bool command,bool input,bool tip) {
    std::printf("final %u %u %u\n",U(command),U(input),U(tip));
}
} // namespace hudlua
