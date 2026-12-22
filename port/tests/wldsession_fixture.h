#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace wldsession {
using U=unsigned;
inline void Check(bool ok,U line=__builtin_LINE()) {
    if (!ok) { std::fflush(stdout);std::fprintf(stderr,"wldsession:%u\n",line); std::abort(); }
}
inline U trial,cycle,loadDelay,frameDelay,startDelay,remaining;
inline bool requested,stopping;
inline void Log(char tag) { std::putchar(tag); }
inline bool Replay() { return trial&1; }
inline bool NoRestart() { return trial&2; }
inline bool Record() { return trial&4; }
inline bool Skip() { return trial&8; }
inline bool Save() { return trial&16; }
inline bool Fail() { return trial%19==8; }
inline bool RecordOK() { return trial%7!=4; }
inline bool EarlyExit() { return trial%17==11; }
inline bool RemoveOnDestroy() { return trial%3==1; }
inline constexpr char script[]=
    "setup={teamInfo={{a=2}},scenarioInfo={map='scenario'},scenarioMods={},"
    "playerName='local',RandomSeed=7}; __language='de'";
inline void Begin() {
    requested=stopping=false;
    loadDelay=trial%3;
    frameDelay=(trial/3)%3;
    startDelay=(trial/9)%3;
}
inline void LoaderRequest(const char* map) {
    Check(!std::strcmp(map,"scenario"));
    requested=true;
    Log('Q');
}
inline bool Ready() { Log('?');return requested && !loadDelay; }
inline void Loaded() { Check(requested);requested=false;Log('L'); }
inline void Update() { if (requested && loadDelay) --loadDelay;Log('u'); }
inline void Shutdown() { remaining=trial%4;stopping=true;Log('X'); }
inline bool Pending() {
    Log('n');
    if (stopping) return remaining>0;
    if (frameDelay) { --frameDelay;return false; }
    return true;
}
inline void Receive() {
    if (stopping) { Check(remaining>0);--remaining; }
    Log('F');
}
inline bool EveryoneReady() {
    Log('e');
    if (startDelay) { --startDelay;return false; }
    return true;
}
inline void Advance(float elapsed) { Check(elapsed==0.125f);Log('Z'); }
inline void Installed(bool recording,bool restart) {
    stopping=false;
    std::printf("J%d%d",recording,restart);
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Host host;
    for (trial=0;trial<n;++trial) {
        std::printf("%u ",trial);
        cycle=0;
        host.Step();
        Check(!host.Phase());
        host.Launch();
        for (U i=0;host.Phase();++i) {
            Check(i<40);
            U before=host.Phase();
            if (before==8) host.Resume();
            if (before==9 && EarlyExit()) host.ExitWhenPlaying();
            host.Step();
            std::printf("/%u.%d ",host.Phase(),host.HasLaunch());
            if (before==2 && Fail() && !requested) {
                Check(host.Phase()==2 && host.Failed());
                host.Exit();
            }
            if (before==11 && host.Phase()==11) {
                if (!cycle && !(trial%5) && !Replay() && !NoRestart()) {
                    host.Restart();
                    Check(host.Phase()==12);
                    ++cycle;
                } else if (trial%13==1) host.Stop();
                else host.Exit();
            }
        }
        host.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace wldsession
