#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>

namespace applife {
using U=std::uint32_t;
inline U trial,mutexClosed,unmapped,fileClosed;
inline void Check(bool value,int line=__builtin_LINE()) {
    if (!value) { std::fprintf(stderr,"application life %u line %d\n",trial,line);std::abort(); }
}
inline bool Input() { return trial&1; }
inline bool Main() { return trial&2; }
inline bool Second() { return trial&4; }
inline bool UI() { return trial&8; }
inline bool Movie() { return trial&16; }
inline bool Mixer() { return trial&32; }
inline bool Profile() { return trial&64; }
inline bool Prefs() { return trial&128; }
inline bool File() { return trial&256; }
inline bool Tracker() { return trial&512; }
inline bool Mapped() { return trial&1024; }
inline U Saver() { return trial%7; }
inline void Event(const char* name) { std::printf(" %s",name); }
inline void Mutex() { if (!mutexClosed++) Event("mutex"); }
inline void FileClose() { if (!fileClosed++) Event("file"); }
inline void UnmapView() { if (!unmapped++) Event("unmap"); }
inline void Tracking(U passes) {
    Check(mutexClosed==passes*Tracker());
    Check(fileClosed==passes*(Tracker() && Mapped()) && unmapped==fileClosed);
}
inline void Restore(U value) { Check(value==Saver());std::printf(" saver%u",value); }
inline void Frontend() { Event("frontend"); }
inline void Views() { Event("ui"); }
inline void Scenes() { Event("scenes"); }
inline void Loader() { Event("loader"); }
inline void Movies() { Event("movies"); }
inline void Graphics() { Event("graphics"); }
inline void Mix() { Event("mixer"); }
inline void Finish() { Event("profile"); }
inline void Save() { Event("save"); }
inline void Clip() { Event("unclip"); }
template<class T> int Run(int argc,char** argv) {
    T target;
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (trial=0;trial<count;++trial) {
        mutexClosed=unmapped=fileClosed=0;
        const char* args[]{"game",Profile()?"/profileaudio":"/other"};
        std::printf("%u",trial);
        target.Step(2,args);
        std::putchar('\n');
    }
    return 0;
}
} // namespace applife
