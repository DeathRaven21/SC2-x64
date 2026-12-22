#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace modsettings {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U trial,saves;
inline int Index() { return trial%7?int(trial%23)-6:0; }
inline bool HasFile() { return trial&2; }
inline std::string Field() {
    return "profile.profiles."+std::to_string(Index())+".options.DLCEnabled";
}
inline std::string Data() {
    if (trial%17==0) return "nil";
    std::string profile=trial%7?"current="+std::to_string(Index())+",":"";
    std::string options=trial%5==2?"":"options={other=1,"+
        std::string(trial%5==1?"DLCEnabled=false":trial%5==3?"DLCEnabled=true":"")+"}";
    auto key=std::to_string(Index()+(trial%11==1));
    return "{"+profile+"profiles={["+key+"]={"+options+"}}}";
}
inline void Save(bool enabled,bool dirty) {
    Check(HasFile());
    saves=saves*5+1+enabled+2*dirty;
}
template<class Probe> int Run(int argc,char** argv) {
    Probe probe;
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<n;++trial) {
        saves=0;
        probe.Setup(Data(),trial&1,trial&4);
        if ((trial%3)==2) probe.MarkChanged();
        std::printf("%u",trial);
        for (bool value:{bool(trial&1),bool(trial&8),true,false,false,true}) {
            probe.Set(value);
            std::printf(" %u%d%d%d.%u",probe.Stored(),probe.Active(),probe.Enabled(),probe.Dirty(),saves);
        }
        std::puts("");
    }
    return 0;
}
} // namespace modsettings
