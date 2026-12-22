#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
namespace beatlogs {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"beatlogs %d\n",line); std::abort(); }
}
// The fixture only records the calls. No log files are opened or removed.
inline U opens,closes,fail;
inline std::FILE* Marker() { return reinterpret_cast<std::FILE*>(&opens); }
inline std::FILE* Open(const char* path,const char* mode) {
    Check(!std::strcmp(mode,"w") && opens==closes);
    std::printf(" +%s",path);
    return ++opens==fail ? nullptr:Marker();
}
inline int Close(std::FILE* f) {
    Check(f==Marker() && opens==closes+1);
    std::printf(" -%u",++closes);
    return 0;
}
inline int Remove(const char* path) { std::printf(" x[%s]",path);return 0; }
struct Trial {
    U i;
    const char* Directory() const { return i&1 ? "logs/":"logs/long-session-name/"; }
    U Start() const { return i%3==0 ? i*13371337u:i*7; }
    U Steps() const { return i%17; }
    int Limit(U j) const { return int((i*7+j/3)%6)-1; }
    bool Keep() const { return i%7==1; }
    bool Desync(U j) const { return (j*13+i)%11==0; }
};
template<class Driver> int Cases(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial trial{i};
        opens=closes=0;
        fail=i%4 ? 0:(i/4)%9+1;
        {
            Driver d(trial);
            for (U j=0;j<trial.Steps();++j)
                d.Rotate(trial.Start()+j+1,trial.Limit(j),trial.Desync(j));
        }
        Check(opens==closes || (opens==fail && opens==closes+1));
        std::puts("");
    }
    return 0;
}
} // namespace beatlogs
