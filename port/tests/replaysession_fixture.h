#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace replaysession {
using U=std::uint32_t;
inline U trial,live;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"replay session %u line %d\n",trial,line); std::abort(); }
}
inline const char* Path(U i) {
    static const char* names[]={"test.SC2Replay","A:/demo.SC2Replay","r:clip","multi://ignore/run",
        "foo:","__bad:","1:/ok","/replay/a/very/long/filename/test","file:///test","missing",
        "badheader","match","u:/replay?tag#details","slot-one","a+9:test",""};
    return names[i%16];
}
inline bool Opening(const char* path,U mode) {
    std::printf("O%u[%s]",mode,path);
    if (!std::strcmp(path,"missing")) return false;
    ++live;
    return true;
}
inline void Released() { Check(live!=0);--live;std::putchar('x'); }
inline U Seed() { return 0x713c489e +trial*81744283; }
inline U Sources() { return trial%11==5 ? 37:trial%5; }
inline std::string Name() { return std::string(trial%21,'t')+std::to_string(trial); }
inline std::string Bytes(const char* path) {
    std::string b;
    auto word=[&](U n){ b.append(reinterpret_cast<const char*>(&n),4); };
    auto str=[&](const std::string& s){ b+=s; b.push_back(0); };
    str(!std::strcmp(path,"badheader")?"Other v1":"Supreme Commander v1.26");
    str("\r\n");
    b+="Replay v1.9\r\n";
    str(Name());
    str("\r\n\032");
    word(0); word(0);
    b.push_back(char(Sources()));
    for (U j=0;j<Sources();++j) { str("guest-"+std::to_string(j));word(j*97+30); }
    b.push_back(1);
    b.push_back(0);
    word(Seed());
    b+="NEXT";
    return b;
}
inline const char* Setup="function LOC(t) assert(t=='<LOC Engine0031>Local'); return 'Localized observer' end";
inline void Registration(const char* name,const char* help) {
    Check(!std::strcmp(name,"LaunchReplaySession"));
    Check(!std::strcmp(help,"bool LaunchReplaySession(filename) - starts a replay of a given file, returns false if unable to launch"));
}

template<class T> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    {
        T host;
        for (trial=0;trial<n;++trial) {
            const char* path=Path(trial);
            host.Probe(path,(trial/16)%4);
            auto script=std::string("ok=LaunchReplaySession('")+path+"')";
            bool success=host.Launch(script.c_str());
            std::printf("L%u",success);
            host.State(success);
            std::printf("N%u\n",live);
        }
    }
    Check(!live);
    return 0;
}
} // namespace replaysession
