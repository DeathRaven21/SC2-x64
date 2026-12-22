#pragma once
#include "float_fixture.h"
#include <string>

namespace framedump {
using U=uint32_t;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* names[]={"dump_outputFrameNumber","dump_Rate","dump_Frames","dump_Frame"};
inline U trial,picks,times;
inline const char* Start() { return trial%4==2?"old/capture directory":""; }
inline const char* Profile() { std::printf("profile "); return "Q:/virtual/user"; }
inline const char* Default() { std::printf("default "); return "R:/virtual/screenshots/"; }
inline bool Pick(const wchar_t* start) {
    std::printf("pick ");
    for (;*start;++start) std::printf("%04x",U(*start));
    std::putchar(' ');
    return (trial+picks++)%3!=0;
}
inline int64_t Now() { return 1611355500+int64_t(trial)*88888+times++*4567; }
inline void Sample(uint64_t& seconds,U& ms) { seconds=100; ms=123; }
inline void Text(const char* text) { std::printf("[%s] ",text); }
inline void Status(int number,U rate,int remaining,const std::string& stamp,const std::string& path) {
    Print(number); Print(rate); Print(remaining);
    Text(stamp.c_str()); Text(path.c_str());
}
template<class Host> int Run(int argc,char** argv) {
    Host host;
    for (auto name:names) host.Describe(name);
    host.Show();
    U n=argc>1?std::atoi(argv[1]):512;
    for (trial=0;trial<n;++trial) {
        picks=times=0;
        host.Begin();
        auto run=[&](const std::string& line){ host.Execute(line.c_str()); host.Show(); };
        run("dump_outputFrameNumber "+std::to_string(int(trial*37)-177));
        run(trial%2?"dump_Rate 42.125":"dump_Rate 60");
        run(trial%5==2?"dump_Frames":"dump_Frame .");
        run("dump_Frames");
        run("dump_Frames ignored");
        run("dump_Frame \"custom folder\"");
        run("dump_Frame .");
        run("dump_Frame");
        run("dump_Frame unused arguments");
        run("dump_Frames");
        run("dump_Frames");
        Print(picks); Print(times);
        std::putchar('\n');
    }
    return 0;
}
} // namespace framedump
