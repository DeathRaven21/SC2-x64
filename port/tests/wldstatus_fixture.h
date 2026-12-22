#pragma once
#include "uipause_fixture.h"
#include <string>

namespace wldstatus {
using namespace uipause;

struct Case : Plan {
    bool Restart() const { return i%5!=1; }
    bool Over() const { return i%3!=1; }
    bool Recording() const { return i%7<3; }
    bool Observe() const { return i%11>5; }
    bool Menu() const { return i%5==3; }
    bool Manager() const { return Session() && i%3==0; }
    U Count() const { return (i/3)%5; }
    U Index() const { return i%5==2 || !Count() ? 255:i%Count(); }
    std::string Name(U slot) const {
        if (slot==1) return std::string("Alpha\0Beta",10);
        if (slot==2) return "long player name beyond the small string limit";
        return "slot_"+std::to_string(i*10+slot);
    }
    const char* Arg() const {
        const char* args[]={"","true","false","nil","0","1","'false'","{}"};
        return args[(i/3)%8];
    }
    std::string Script() const {
        return std::string(R"lua(
local function display(...)
    if select('#',...)==0 then return '-' end
    return tostring(...)
end
local names=SessionGetCommandSourceNames()
local desc=SessionGetScenarioInfo()
if names then
    assert(desc==seed and desc.map=='frozen')
    names[1]='changed'
    names=table.concat(SessionGetCommandSourceNames(),',')
end
local fields={display(SessionIsGameOver()),display(SessionIsPaused()),
              display(SessionIsReplay()), display(SessionIsBeingRecorded()),
              display(SessionIsMultiplayer()), display(SessionIsObservingAllowed()),
              display(SessionCanRestart()),display(SessionGetLocalCommandSource()),
              names or '-',display(desc and desc.map)}
assert(select('#',SessionTogglePause())==0)
fields[#fields+1]=display(SessionIsPaused())
assert(select('#',SessionRequestPause())==0)
fields[#fields+1]=display(SessionIsPaused())
assert(select('#',SessionResume()lua")+Arg()+R"lua())==0)
fields[#fields+1]=display(SessionIsPaused())
assert(select('#',DeactivateUI()lua"+Arg()+R"lua())==0)
result=table.concat(fields,':')
)lua";
    }
};
inline void Report(const std::string& s,bool hidden) { std::printf(" %s H%u",s.c_str(),U(hidden)); }
inline void Clear() { std::printf(" C"); }
inline bool Blocks(Case p) { std::printf(" M"); return p.Menu(); }
inline void Eject() { std::printf(" E"); }
inline void Disconnect() { std::printf(" D"); }
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        Case p{{i}};
        std::printf("%u",i);
        Host h(p);
        h.Test(p);
        std::putchar('\n');
    }
    return 0;
}
} // namespace wldstatus
