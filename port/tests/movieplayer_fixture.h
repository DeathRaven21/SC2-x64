#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace movieplayer {
using U=std::uint32_t;
inline U trial,mode,queries,state,frames,pumps;
inline bool active,stopping;
inline char testMemory[100]{};
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"movie player %u line %d\n",trial,line); std::abort(); }
}
inline void Trace(char op,U n=0) { std::printf("%c%u ",op,n); }
inline void Number(float value) {
    U bits;
    std::memcpy(&bits,&value,4);
    Trace('f',bits);
}
inline const char* Name() { return trial%2?"movie.sfd":"movie"; }
inline U Width() { return trial%20+10; }
inline U Height() { return trial%13+5; }
inline U Total() { return trial*13+250; }
inline U Rate() { return trial%2 ? 23976 : trial%3 ? 59940 : 30000; }
inline U Tracks() { return mode==1?0:1; }
inline bool Stream() { return trial%3!=2; }
inline const char* Resolve(const char* path) {
    Check(!std::strcmp(path,"movie.usm"));
    Trace('R');
    return mode?"resolved.usm":"";
}
inline void Loaded(bool stream) {
    state=2;
    queries=frames=pumps=0;
    active=stopping=false;
    Trace('F',stream);
}
inline void Prepare() { Trace('P');state=3; }
inline void Pump() {
    Trace('p',++pumps);
    if (state==3 && pumps>trial%3) state=mode==3?7:4;
    Check(pumps<40);
}
inline U Status() { Trace('q',state); return state; }
inline void Begin() { Trace('B');active=true;queries=0; }
inline void CloseThread() { Trace('C');active=false; }
inline bool Active() {
    if (active && (state==6 || state==0) && ++queries>trial%4) active=false;
    Trace('a',active);
    return active;
}
inline void Stop() { Trace('X');state=0;stopping=true; }
inline void Start() { Trace('s');state=5;stopping=false;frames=trial%3+1; }
inline void Update() { Trace('u'); }
inline int FrameReady() { Trace('r',frames); return frames ? 1 : trial%2 ? 2 : 0; }
inline void Take(bool present) { Check(frames>0);Trace(present?'t':'d',frames--); }
inline void Subtitle(char* target,unsigned capacity) {
    Trace('S',capacity);
    Check(capacity==1024);
    std::snprintf(target,capacity,"subtitle-%u",trial*17+state);
}
inline void Closed() { Trace('x'); }
inline void Metadata(int w,int h,int total,float fps) {
    Trace('w',w); Trace('h',h); Trace('n',total); Number(fps);
}
inline void Text(const char* s) { std::printf("[%s]",s); }

template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (trial=0;trial<count;++trial) {
        mode=trial%14;
        {
            T player;
            player.Query();
            bool result=player.Open(Name(),Stream(),trial%2?int(trial%11):-1,trial%5?7:-1);
            Trace('o',result);
            player.Query();
            if (result) {
                player.Play(int(trial*233));
                player.Play(0);
                player.Query();
                player.Caption();
                player.SetTrack(7);
                player.Pause(true);
                player.Pause(false);
                frames=2;
                player.Update(false);
                player.Caption();
                player.Restart();
                player.Update(true);
                player.Query();
                state=mode==7?7:6;
                player.Update(false);
                player.Query();
                player.Stop();
            }
            player.Close();
            player.Query();
            player.Caption();
            player.Close();
            player.Play(1);
            player.Pause(true);
            player.SetTrack(-1);
            player.Restart();
        }
        Check(!active);
        std::puts("");
    }
    return 0;
}
} // namespace movieplayer
