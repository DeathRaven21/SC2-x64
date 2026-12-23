#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace gamestartup {
using U=std::uint32_t;
inline U trial;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"startup %u line %d\n",trial,line);std::abort(); }
}
inline bool Fail() { return trial&16; }
inline bool Manager() { return trial&32; }
inline bool Enabled() { return trial&64; }
inline const char* Script() {
    return R"lua(
function reset(bad,existing,enabled)
    failure=bad
    exists=existing
    option=enabled
    profile=''
    launch=''
    FrontEndData={}
end
function import(path)
    if path=='/lua/user/prefs.lua' then
        return {ProfilesExist=function() profile=profile..'?';return exists end,
                CreateProfile=function(name) profile=profile..name end}
    end
    assert(path=='/lua/SinglePlayerLaunch.lua')
    return {StartCommandLineSession=function(map,perf)
        launch=map..':'..tostring(perf)
        if failure then error('failure',0) end
    end}
end
function LOC(t) return 'Local' end
)lua";
}
inline std::string Setup() {
    return std::string("reset(")+(Fail()?"true":"false")+","+
        (trial&128?"true":"false")+","+(Enabled()?"true":"false")+")";
}
inline void Debugger() { std::putchar('d'); }
inline void User() { std::putchar('u'); }
inline void Execute(const char* command) { std::printf("C[%s]",command); }
inline void Splash() { std::putchar('S'); }
inline void Message(const char* caption,const char* text) { std::printf("M[%s|%s]",caption,text); }
inline void Invite(std::uint64_t id) { std::printf("I[%llx]",static_cast<unsigned long long>(id)); }
inline void Replay(const char* name) { std::printf("R[%s]",name); }
inline void Save(const char* path) { std::printf("F[%s]",path); }
inline void Scenario(const char* id,const char* path,bool prepared) {
    std::printf("H%d[%s|%s]",int(prepared),id,path);
}
inline void Trace(bool queued,const char* name,const char* path,const char* replay) {
    std::printf(" %d[%s|%s|%s]\n",int(queued),name,path,replay);
}
inline std::vector<const char*> Args() {
    std::vector<const char*> args{"app"};
    auto mode=(trial>>8);
    if (mode&1) args.push_back("/DeBug");
    if (mode&2) args.push_back("/showlog");
    if (mode&4) args.push_back("/UiAltClick");
    static const char* names[]{"quick","slot with spaces","dir/file.ext","C:\\save\\slot1",
        "/absolute/path","A:relative","quoted%sign.slot","\\\\share\\dir\\slot"};
    auto* path=names[((trial>>5)^mode)%8];
    auto add=[&](const char* key,const char* value) { args.push_back(key);args.push_back(value); };
    switch (trial%16) {
    case 0: break;
    case 1: add("/map",path);break;
    case 2: add("/SCENARIO",path);break;
    case 3: add("/replay",path);break;
    case 4: add("/loadskirmish",path);break;
    case 5: add("/loadcampaign",path);break;
    case 6: args.push_back("/perf");break;
    case 7: add("+connect_lobby","4294967297");break;
    case 8: add("/map","ignored");add("/scenario",path);break;
    case 9: add("/loadcampaign","ignored");add("/loadskirmish",path);break;
    case 10: add("/loadskirmish","ignored");add("/replay",path);break;
    case 11: add("/replay","ignored");add("/map",path);add("/map","second");break;
    case 12: add("+connect_lobby","22");args.push_back("/perf");break;
    case 13: args.push_back(mode&1?"/scenario":"/replay");break;
    case 14: add("+connect_lobby",mode&1?"  1234suffix":"-17");break;
    case 15: add("/loadcampaign",path);args.push_back("/perf");break;
    }
    return args;
}
template<class T> int Run(int argc,char** argv) {
    T host;
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        std::printf("%u ",trial);
        auto args=Args();
        host.Run(int(args.size()),args.data());
    }
    return 0;
}
} // namespace gamestartup
